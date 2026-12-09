#define _POSIX_C_SOURCE 200809L

#include "strassen.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double seconds_since(const struct timespec *start, const struct timespec *end) {
    return (double)(end->tv_sec - start->tv_sec) + (double)(end->tv_nsec - start->tv_nsec) / 1e9;
}

int main(int argc, char **argv) {
    size_t max_size = 1024U;
    unsigned digits = 32U;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--max-size") == 0 && i + 1 < argc) max_size = (size_t)strtoul(argv[++i], NULL, 10);
        else if (strcmp(argv[i], "--digits") == 0 && i + 1 < argc) digits = (unsigned)strtoul(argv[++i], NULL, 10);
        else { fprintf(stderr, "Uso: %s [--max-size potencia_de_dos] [--digits n]\n", argv[0]); return EXIT_FAILURE; }
    }
    printf("size,seconds,digits,checksum_digits\n");
    for (size_t n = 2U; n <= max_size; n *= 2U) {
        BigMatrix *a = matrix_create(n), *b = matrix_create(n);
        matrix_fill_pattern(a, digits); matrix_fill_pattern(b, digits);
        struct timespec start, end;
        if (clock_gettime(CLOCK_MONOTONIC, &start) != 0) return EXIT_FAILURE;
        BigMatrix *result = strassen_multiply(a, b);
        if (clock_gettime(CLOCK_MONOTONIC, &end) != 0) return EXIT_FAILURE;
        mpz_t checksum; mpz_init(checksum); matrix_checksum(result, checksum);
        printf("%zu,%.9f,%u,%zu\n", n, seconds_since(&start, &end), digits, mpz_sizeinbase(checksum, 10));
        mpz_clear(checksum); matrix_destroy(result); matrix_destroy(a); matrix_destroy(b);
        if (n > max_size / 2U) break;
    }
    return EXIT_SUCCESS;
}
