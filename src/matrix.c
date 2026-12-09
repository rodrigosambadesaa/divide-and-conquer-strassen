#include "matrix.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static void fail_allocation(void) {
    fprintf(stderr, "No se pudo reservar memoria para la matriz.\n");
    exit(EXIT_FAILURE);
}

BigMatrix *matrix_create(size_t n) {
    if (n == 0 || n > SIZE_MAX / n || n * n > SIZE_MAX / sizeof(mpz_t)) {
        errno = EOVERFLOW;
        fail_allocation();
    }
    BigMatrix *matrix = calloc(1, sizeof(*matrix));
    if (matrix == NULL) fail_allocation();
    matrix->n = n;
    matrix->values = malloc(n * n * sizeof(*matrix->values));
    if (matrix->values == NULL) {
        free(matrix);
        fail_allocation();
    }
    for (size_t i = 0; i < n * n; ++i) mpz_init(matrix->values[i]);
    return matrix;
}

void matrix_destroy(BigMatrix *matrix) {
    if (matrix == NULL) return;
    for (size_t i = 0; i < matrix->n * matrix->n; ++i) mpz_clear(matrix->values[i]);
    free(matrix->values);
    free(matrix);
}

mpz_ptr matrix_at(BigMatrix *matrix, size_t row, size_t column) { return matrix->values[row * matrix->n + column]; }
mpz_srcptr matrix_at_const(const BigMatrix *matrix, size_t row, size_t column) { return matrix->values[row * matrix->n + column]; }
void matrix_set_ui(BigMatrix *matrix, size_t row, size_t column, unsigned long value) { mpz_set_ui(matrix_at(matrix, row, column), value); }

void matrix_set_str(BigMatrix *matrix, size_t row, size_t column, const char *value) {
    if (mpz_set_str(matrix_at(matrix, row, column), value, 10) != 0) {
        fprintf(stderr, "Entero decimal invalido: %s\n", value);
        exit(EXIT_FAILURE);
    }
}

void matrix_zero(BigMatrix *matrix) {
    for (size_t i = 0; i < matrix->n * matrix->n; ++i) mpz_set_ui(matrix->values[i], 0);
}

void matrix_fill_pattern(BigMatrix *matrix, unsigned digits) {
    if (digits == 0) digits = 1;
    char *seed = malloc((size_t)digits + 1U);
    if (seed == NULL) fail_allocation();
    seed[0] = '1';
    for (unsigned i = 1; i < digits; ++i) seed[i] = '7';
    seed[digits] = '\0';
    mpz_t base;
    mpz_init(base);
    if (mpz_set_str(base, seed, 10) != 0) exit(EXIT_FAILURE);
    free(seed);
    for (size_t row = 0; row < matrix->n; ++row)
        for (size_t column = 0; column < matrix->n; ++column)
            mpz_add_ui(matrix_at(matrix, row, column), base, (unsigned long)((row * 17U + column * 31U) % 997U));
    mpz_clear(base);
}

int matrix_equal(const BigMatrix *left, const BigMatrix *right) {
    if (left->n != right->n) return 0;
    for (size_t i = 0; i < left->n * left->n; ++i)
        if (mpz_cmp(left->values[i], right->values[i]) != 0) return 0;
    return 1;
}

void matrix_checksum(const BigMatrix *matrix, mpz_t result) {
    mpz_set_ui(result, 0);
    for (size_t i = 0; i < matrix->n * matrix->n; ++i) mpz_add(result, result, matrix->values[i]);
}
