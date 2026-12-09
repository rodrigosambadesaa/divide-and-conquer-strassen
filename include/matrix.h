#ifndef STRASSEN_MATRIX_H
#define STRASSEN_MATRIX_H

#include <gmp.h>
#include <stddef.h>

typedef struct {
    size_t n;
    mpz_t *values;
} BigMatrix;

BigMatrix *matrix_create(size_t n);
void matrix_destroy(BigMatrix *matrix);
mpz_ptr matrix_at(BigMatrix *matrix, size_t row, size_t column);
mpz_srcptr matrix_at_const(const BigMatrix *matrix, size_t row, size_t column);
void matrix_set_ui(BigMatrix *matrix, size_t row, size_t column, unsigned long value);
void matrix_set_str(BigMatrix *matrix, size_t row, size_t column, const char *value);
void matrix_zero(BigMatrix *matrix);
void matrix_fill_pattern(BigMatrix *matrix, unsigned digits);
int matrix_equal(const BigMatrix *left, const BigMatrix *right);
void matrix_checksum(const BigMatrix *matrix, mpz_t result);

#endif
