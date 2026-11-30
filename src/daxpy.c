#include "daxpy.h"

void daxpy_c(double a, const double *x, const double *y, double *z, size_t n)
{
    /* Keep the reference loop scalar in optimized MSVC builds. */
#pragma loop(no_vector)
    for (size_t i = 0; i < n; ++i) {
        z[i] = a * x[i] + y[i];
    }
}
