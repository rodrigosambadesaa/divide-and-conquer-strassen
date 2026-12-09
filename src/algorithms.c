#include "strassen.h"

#include <stdio.h>
#include <stdlib.h>

static int valid_matrices(const BigMatrix *left, const BigMatrix *right) {
    return left != NULL && right != NULL && left->n == right->n;
}

BigMatrix *conventional_multiply(const BigMatrix *left, const BigMatrix *right) {
    if (!valid_matrices(left, right)) return NULL;
    BigMatrix *result = matrix_create(left->n);
    matrix_zero(result);
    for (size_t i = 0; i < left->n; ++i)
        for (size_t k = 0; k < left->n; ++k)
            for (size_t j = 0; j < left->n; ++j)
                mpz_addmul(matrix_at(result, i, j), matrix_at_const(left, i, k), matrix_at_const(right, k, j));
    return result;
}

BigMatrix *blocked_multiply(const BigMatrix *left, const BigMatrix *right, size_t block_size) {
    if (!valid_matrices(left, right) || block_size == 0) return NULL;
    BigMatrix *result = matrix_create(left->n);
    matrix_zero(result);
    size_t n = left->n;
    for (size_t ii = 0; ii < n; ii += block_size)
        for (size_t kk = 0; kk < n; kk += block_size)
            for (size_t jj = 0; jj < n; jj += block_size) {
                size_t i_end = ii + block_size < n ? ii + block_size : n;
                size_t k_end = kk + block_size < n ? kk + block_size : n;
                size_t j_end = jj + block_size < n ? jj + block_size : n;
                for (size_t i = ii; i < i_end; ++i)
                    for (size_t k = kk; k < k_end; ++k)
                        for (size_t j = jj; j < j_end; ++j)
                            mpz_addmul(matrix_at(result, i, j), matrix_at_const(left, i, k), matrix_at_const(right, k, j));
            }
    return result;
}

BigMatrix *winograd_multiply(const BigMatrix *left, const BigMatrix *right) {
    if (!valid_matrices(left, right)) return NULL;
    size_t n = left->n;
    BigMatrix *result = matrix_create(n);
    mpz_t *row_factor = calloc(n, sizeof(*row_factor));
    mpz_t *column_factor = calloc(n, sizeof(*column_factor));
    if (row_factor == NULL || column_factor == NULL) {
        fprintf(stderr, "No se pudo reservar memoria para Winograd.\n");
        exit(EXIT_FAILURE);
    }
    for (size_t i = 0; i < n; ++i) mpz_init(row_factor[i]);
    for (size_t j = 0; j < n; ++j) mpz_init(column_factor[j]);
    for (size_t i = 0; i < n; ++i) {
        mpz_set_ui(row_factor[i], 0);
        for (size_t k = 0; k + 1 < n; k += 2)
            mpz_addmul(row_factor[i], matrix_at_const(left, i, k), matrix_at_const(left, i, k + 1));
    }
    for (size_t j = 0; j < n; ++j) {
        mpz_set_ui(column_factor[j], 0);
        for (size_t k = 0; k + 1 < n; k += 2)
            mpz_addmul(column_factor[j], matrix_at_const(right, k, j), matrix_at_const(right, k + 1, j));
    }
    mpz_t t1, t2, product;
    mpz_inits(t1, t2, product, NULL);
    for (size_t i = 0; i < n; ++i) {
        for (size_t j = 0; j < n; ++j) {
            mpz_neg(matrix_at(result, i, j), row_factor[i]);
            mpz_sub(matrix_at(result, i, j), matrix_at(result, i, j), column_factor[j]);
            for (size_t k = 0; k + 1 < n; k += 2) {
                mpz_add(t1, matrix_at_const(left, i, k), matrix_at_const(right, k + 1, j));
                mpz_add(t2, matrix_at_const(left, i, k + 1), matrix_at_const(right, k, j));
                mpz_mul(product, t1, t2);
                mpz_add(matrix_at(result, i, j), matrix_at(result, i, j), product);
            }
            if ((n & 1U) != 0U)
                mpz_addmul(matrix_at(result, i, j), matrix_at_const(left, i, n - 1), matrix_at_const(right, n - 1, j));
        }
    }
    mpz_clears(t1, t2, product, NULL);
    for (size_t i = 0; i < n; ++i) mpz_clear(row_factor[i]);
    for (size_t j = 0; j < n; ++j) mpz_clear(column_factor[j]);
    free(row_factor); free(column_factor);
    return result;
}
