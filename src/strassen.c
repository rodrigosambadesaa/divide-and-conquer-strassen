#include "strassen.h"

#include <stdio.h>
#include <stdlib.h>

static int is_power_of_two(size_t n) { return n != 0 && (n & (n - 1U)) == 0; }

static void add_or_sub(const BigMatrix *a, const BigMatrix *b, BigMatrix *out, int subtract) {
    for (size_t i = 0; i < a->n * a->n; ++i) {
        if (subtract) mpz_sub(out->values[i], a->values[i], b->values[i]);
        else mpz_add(out->values[i], a->values[i], b->values[i]);
    }
}

static void copy_quadrant(const BigMatrix *source, BigMatrix *target, size_t row0, size_t col0) {
    for (size_t row = 0; row < target->n; ++row)
        for (size_t col = 0; col < target->n; ++col)
            mpz_set(matrix_at(target, row, col), matrix_at_const(source, row + row0, col + col0));
}

static void join_quadrants(BigMatrix *out, const BigMatrix *c11, const BigMatrix *c12,
                           const BigMatrix *c21, const BigMatrix *c22) {
    size_t half = c11->n;
    for (size_t row = 0; row < half; ++row) {
        for (size_t col = 0; col < half; ++col) {
            mpz_set(matrix_at(out, row, col), matrix_at_const(c11, row, col));
            mpz_set(matrix_at(out, row, col + half), matrix_at_const(c12, row, col));
            mpz_set(matrix_at(out, row + half, col), matrix_at_const(c21, row, col));
            mpz_set(matrix_at(out, row + half, col + half), matrix_at_const(c22, row, col));
        }
    }
}

static void base_multiply(const BigMatrix *a, const BigMatrix *b, BigMatrix *out) {
    matrix_zero(out);
    for (size_t row = 0; row < a->n; ++row)
        for (size_t col = 0; col < a->n; ++col)
            for (size_t k = 0; k < a->n; ++k)
                mpz_addmul(matrix_at(out, row, col), matrix_at_const(a, row, k), matrix_at_const(b, k, col));
}

static void multiply_recursive(const BigMatrix *a, const BigMatrix *b, BigMatrix *out) {
    if (a->n <= 2U) {
        base_multiply(a, b, out);
        return;
    }
    size_t half = a->n / 2U;
    BigMatrix *a11 = matrix_create(half), *a12 = matrix_create(half), *a21 = matrix_create(half), *a22 = matrix_create(half);
    BigMatrix *b11 = matrix_create(half), *b12 = matrix_create(half), *b21 = matrix_create(half), *b22 = matrix_create(half);
    copy_quadrant(a, a11, 0, 0); copy_quadrant(a, a12, 0, half);
    copy_quadrant(a, a21, half, 0); copy_quadrant(a, a22, half, half);
    copy_quadrant(b, b11, 0, 0); copy_quadrant(b, b12, 0, half);
    copy_quadrant(b, b21, half, 0); copy_quadrant(b, b22, half, half);

    BigMatrix *m1 = matrix_create(half), *m2 = matrix_create(half), *m3 = matrix_create(half), *m4 = matrix_create(half);
    BigMatrix *m5 = matrix_create(half), *m6 = matrix_create(half), *m7 = matrix_create(half);
    BigMatrix *t1 = matrix_create(half), *t2 = matrix_create(half);

    add_or_sub(a11, a22, t1, 0); add_or_sub(b11, b22, t2, 0); multiply_recursive(t1, t2, m1);
    add_or_sub(a21, a22, t1, 0); multiply_recursive(t1, b11, m2);
    add_or_sub(b12, b22, t1, 1); multiply_recursive(a11, t1, m3);
    add_or_sub(b21, b11, t1, 1); multiply_recursive(a22, t1, m4);
    add_or_sub(a11, a12, t1, 0); multiply_recursive(t1, b22, m5);
    add_or_sub(a21, a11, t1, 1); add_or_sub(b11, b12, t2, 0); multiply_recursive(t1, t2, m6);
    add_or_sub(a12, a22, t1, 1); add_or_sub(b21, b22, t2, 0); multiply_recursive(t1, t2, m7);

    BigMatrix *c11 = matrix_create(half), *c12 = matrix_create(half), *c21 = matrix_create(half), *c22 = matrix_create(half);
    add_or_sub(m1, m4, t1, 0); add_or_sub(t1, m5, t2, 1); add_or_sub(t2, m7, c11, 0);
    add_or_sub(m3, m5, c12, 0); add_or_sub(m2, m4, c21, 0);
    add_or_sub(m1, m2, t1, 1); add_or_sub(t1, m3, t2, 0); add_or_sub(t2, m6, c22, 0);
    join_quadrants(out, c11, c12, c21, c22);

    matrix_destroy(c11); matrix_destroy(c12); matrix_destroy(c21); matrix_destroy(c22);
    matrix_destroy(m1); matrix_destroy(m2); matrix_destroy(m3); matrix_destroy(m4);
    matrix_destroy(m5); matrix_destroy(m6); matrix_destroy(m7); matrix_destroy(t1); matrix_destroy(t2);
    matrix_destroy(a11); matrix_destroy(a12); matrix_destroy(a21); matrix_destroy(a22);
    matrix_destroy(b11); matrix_destroy(b12); matrix_destroy(b21); matrix_destroy(b22);
}

BigMatrix *strassen_multiply(const BigMatrix *left, const BigMatrix *right) {
    if (left == NULL || right == NULL || left->n != right->n || !is_power_of_two(left->n)) {
        fprintf(stderr, "Strassen requiere matrices cuadradas del mismo tamaño potencia de dos.\n");
        return NULL;
    }
    BigMatrix *result = matrix_create(left->n);
    multiply_recursive(left, right, result);
    return result;
}
