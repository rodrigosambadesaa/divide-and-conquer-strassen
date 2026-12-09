#define _POSIX_C_SOURCE 200809L

#include "strassen.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef BigMatrix *(*MultiplyFunction)(const BigMatrix *, const BigMatrix *);

static double elapsed(const struct timespec *start, const struct timespec *end) {
    return (double)(end->tv_sec - start->tv_sec) + (double)(end->tv_nsec - start->tv_nsec) / 1e9;
}

static BigMatrix *blocked_default(const BigMatrix *a, const BigMatrix *b) { return blocked_multiply(a, b, 32U); }

static void run_algorithm(const char *name, MultiplyFunction function, size_t max_size, unsigned digits) {
    for (size_t n = 2U; n <= max_size; n *= 2U) {
        BigMatrix *a = matrix_create(n), *b = matrix_create(n);
        matrix_fill_pattern(a, digits); matrix_fill_pattern(b, digits);
        struct timespec start, end;
        clock_gettime(CLOCK_MONOTONIC, &start);
        BigMatrix *result = function(a, b);
        clock_gettime(CLOCK_MONOTONIC, &end);
        mpz_t checksum; mpz_init(checksum); matrix_checksum(result, checksum);
        printf("%s,%zu,%.9f,%u,%zu\n", name, n, elapsed(&start, &end), digits, mpz_sizeinbase(checksum, 10));
        mpz_clear(checksum); matrix_destroy(result); matrix_destroy(a); matrix_destroy(b);
        if (n > max_size / 2U) break;
    }
}

int main(int argc, char **argv) {
    size_t max_size = 256U;
    unsigned digits = 32U;
    const char *selected = "all";
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--max-size") == 0 && i + 1 < argc) max_size = (size_t)strtoul(argv[++i], NULL, 10);
        else if (strcmp(argv[i], "--digits") == 0 && i + 1 < argc) digits = (unsigned)strtoul(argv[++i], NULL, 10);
        else if (strcmp(argv[i], "--algorithm") == 0 && i + 1 < argc) selected = argv[++i];
        else { fprintf(stderr, "Uso: %s [--max-size n] [--digits n] [--algorithm all|conventional|blocked|winograd|strassen]\n", argv[0]); return EXIT_FAILURE; }
    }
    printf("algorithm,size,seconds,digits,checksum_digits\n");
    if (strcmp(selected, "all") == 0 || strcmp(selected, "conventional") == 0) run_algorithm("conventional", conventional_multiply, max_size, digits);
    if (strcmp(selected, "all") == 0 || strcmp(selected, "blocked") == 0) run_algorithm("blocked", blocked_default, max_size, digits);
    if (strcmp(selected, "all") == 0 || strcmp(selected, "winograd") == 0) run_algorithm("winograd", winograd_multiply, max_size, digits);
    if (strcmp(selected, "all") == 0 || strcmp(selected, "strassen") == 0) run_algorithm("strassen", strassen_multiply, max_size, digits);
    return EXIT_SUCCESS;
}
