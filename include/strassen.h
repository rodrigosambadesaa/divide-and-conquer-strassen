#ifndef STRASSEN_H
#define STRASSEN_H

#include "matrix.h"

BigMatrix *strassen_multiply(const BigMatrix *left, const BigMatrix *right);

BigMatrix *conventional_multiply(const BigMatrix *left, const BigMatrix *right);
BigMatrix *blocked_multiply(const BigMatrix *left, const BigMatrix *right, size_t block_size);
BigMatrix *winograd_multiply(const BigMatrix *left, const BigMatrix *right);

#endif
