#ifndef DAXPY_H
#define DAXPY_H

#include <stddef.h>

void daxpy_c(double a, const double *x, const double *y, double *z, size_t n);
void daxpy_asm(double a, const double *x, const double *y, double *z, size_t n);

#endif
