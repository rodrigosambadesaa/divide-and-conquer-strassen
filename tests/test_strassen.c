#include "strassen.h"

#include <stdio.h>
#include <stdlib.h>

static void require(int condition, const char *message) {
    if (!condition) { fprintf(stderr, "Fallo: %s\n", message); exit(EXIT_FAILURE); }
}

static void test_known_2x2(void) {
    BigMatrix *a = matrix_create(2), *b = matrix_create(2);
    matrix_set_str(a, 0, 0, "123456789012345678901234567890"); matrix_set_ui(a, 0, 1, 2);
    matrix_set_ui(a, 1, 0, 3); matrix_set_ui(a, 1, 1, 4);
    matrix_set_ui(b, 0, 0, 5); matrix_set_ui(b, 0, 1, 6);
    matrix_set_ui(b, 1, 0, 7); matrix_set_ui(b, 1, 1, 8);
    BigMatrix *c = strassen_multiply(a, b);
    mpz_t expected; mpz_init_set_str(expected, "617283945061728394506172839464", 10);
    require(mpz_cmp(matrix_at_const(c, 0, 0), expected) == 0, "producto BigInteger 2x2");
    mpz_set_str(expected, "740740734074074073407407407356", 10);
    require(mpz_cmp(matrix_at_const(c, 0, 1), expected) == 0, "producto 2x2");
    mpz_clear(expected); matrix_destroy(c); matrix_destroy(a); matrix_destroy(b);
}

static void test_identity_sizes(void) {
    for (size_t n = 1; n <= 32; n *= 2U) {
        BigMatrix *a = matrix_create(n), *identity = matrix_create(n);
        matrix_fill_pattern(a, 80U);
        for (size_t i = 0; i < n; ++i) matrix_set_ui(identity, i, i, 1U);
        BigMatrix *result = strassen_multiply(a, identity);
        require(matrix_equal(a, result), "A * I debe ser A en todos los tamaños");
        matrix_destroy(result); matrix_destroy(identity); matrix_destroy(a);
    }
}

static void test_alternative_algorithms(void) {
    BigMatrix *a = matrix_create(8), *b = matrix_create(8);
    matrix_fill_pattern(a, 40U); matrix_fill_pattern(b, 40U);
    BigMatrix *reference = strassen_multiply(a, b);
    BigMatrix *conventional = conventional_multiply(a, b);
    BigMatrix *blocked = blocked_multiply(a, b, 4U);
    BigMatrix *winograd = winograd_multiply(a, b);
    require(matrix_equal(reference, conventional), "convencional coincide con Strassen");
    require(matrix_equal(reference, blocked), "bloques coincide con Strassen");
    require(matrix_equal(reference, winograd), "Winograd coincide con Strassen");
    matrix_destroy(winograd); matrix_destroy(blocked); matrix_destroy(conventional);
    matrix_destroy(reference); matrix_destroy(b); matrix_destroy(a);
}

int main(void) {
    test_known_2x2();
    test_identity_sizes();
    test_alternative_algorithms();
    puts("Todas las pruebas de Strassen han pasado.");
    return EXIT_SUCCESS;
}
