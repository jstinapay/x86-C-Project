#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "daxpy.h"

enum { TRIALS = 30, SAMPLE_COUNT = 10, REFERENCE_BLOCK = 1024 };
static const double a = 1.25;

typedef void (*Kernel)(double, const double *, const double *, double *, size_t);

static double time_kernel(Kernel kernel, const double *x, const double *y,
                          double *z, size_t n, double ticks_per_ms)
{
    LARGE_INTEGER start, end;
    QueryPerformanceCounter(&start);
    kernel(a, x, y, z, n);
    QueryPerformanceCounter(&end);
    return (double)(end.QuadPart - start.QuadPart) / ticks_per_ms;
}

static int check_output(const double *x, const double *y, const double *z,
                        size_t n, int assembly)
{
    double reference[REFERENCE_BLOCK];
    const char *name = assembly ? "x86-64" : "C";
    const char *check = assembly ? "C kernel" : "integer reference";

    for (size_t first = 0; first < n; first += REFERENCE_BLOCK) {
        size_t count = n - first;
        if (count > REFERENCE_BLOCK) {
            count = REFERENCE_BLOCK;
        }
        if (assembly) {
            daxpy_c(a, x + first, y + first, reference, count);
        }
        for (size_t j = 0; j < count; ++j) {
            const size_t i = first + j;
            /* All inputs are small integers. Compute the exact result in quarters. */
            const double expected = assembly ? reference[j]
                : (5 * (int)x[i] + 4 * (int)y[i]) / 4.0;
            if (z[i] != expected) {
                fprintf(stderr, "%s correctness vs %s: FAIL at Z[%zu]"
                        " (expected %.17g, got %.17g)\n",
                        name, check, i, expected, z[i]);
                return 0;
            }
        }
    }

    printf("%-6s Z[0..9]:", name);
    for (size_t i = 0; i < SAMPLE_COUNT; ++i) {
        printf(" %.2f", z[i]);
    }
    printf("\n%-6s correctness vs %s: PASS (%zu elements)\n", name, check, n);
    return 1;
}

static int benchmark(unsigned power, double ticks_per_ms)
{
    const size_t n = (size_t)1 << power;
    const size_t bytes = n * sizeof(double);
    double *x = malloc(bytes);
    double *y = malloc(bytes);
    double *z = malloc(bytes);
    if (!x || !y || !z) {
        fprintf(stderr, "Could not allocate three vectors for n = 2^%u.\n", power);
        free(z);
        free(y);
        free(x);
        return 0;
    }

    printf("\nn = 2^%u (%zu elements, %.2f MiB for X/Y/Z)\n",
           power, n, 3.0 * (double)bytes / (1024.0 * 1024.0));
    fflush(stdout);
    for (size_t i = 0; i < n; ++i) {
        x[i] = (int)(i % 101) - 50;
        y[i] = 25 - (int)(i % 53);
    }
    /* Warm up both kernels and fault in the output pages outside timing. */
    daxpy_c(a, x, y, z, n);
    daxpy_asm(a, x, y, z, n);

    double c_total = 0.0;
    double asm_total = 0.0;
    for (int trial = 0; trial < TRIALS; ++trial) {
        if (trial % 2 == 0) {
            c_total += time_kernel(daxpy_c, x, y, z, n, ticks_per_ms);
            asm_total += time_kernel(daxpy_asm, x, y, z, n, ticks_per_ms);
        } else {
            asm_total += time_kernel(daxpy_asm, x, y, z, n, ticks_per_ms);
            c_total += time_kernel(daxpy_c, x, y, z, n, ticks_per_ms);
        }
    }
    printf("Mean over %d trials: C %.3f ms | x86-64 %.3f ms\n",
           TRIALS, c_total / TRIALS, asm_total / TRIALS);

    /* Clear the output before each untimed verification so missed writes fail. */
    memset(z, 0xFF, bytes);
    daxpy_c(a, x, y, z, n);
    const int c_ok = check_output(x, y, z, n, 0);
    memset(z, 0xFF, bytes);
    daxpy_asm(a, x, y, z, n);
    const int asm_ok = check_output(x, y, z, n, 1);
    fflush(stdout);
    free(z);
    free(y);
    free(x);
    return c_ok && asm_ok;
}

int main(int argc, char **argv)
{
    LARGE_INTEGER frequency;
    if (!QueryPerformanceFrequency(&frequency)) {
        fputs("QueryPerformanceFrequency failed.\n", stderr);
        return EXIT_FAILURE;
    }

    unsigned largest = 28;
    if (argc == 2 && (strcmp(argv[1], "28") == 0 ||
                      strcmp(argv[1], "29") == 0 ||
                      strcmp(argv[1], "30") == 0)) {
        largest = (unsigned)atoi(argv[1]);
    } else if (argc != 1) {
        fprintf(stderr, "Usage: %s [28|29|30]\n", argv[0]);
        return EXIT_FAILURE;
    }

#ifdef _DEBUG
    puts("DAXPY benchmark | Debug x64");
#else
    puts("DAXPY benchmark | Release x64");
#endif
    printf("A = %.2f | one warm-up and %d timed calls per kernel and size\n",
           a, TRIALS);

    const double ticks_per_ms = (double)frequency.QuadPart / 1000.0;
    const unsigned powers[] = {20, 24, largest};
    for (size_t i = 0; i < sizeof powers / sizeof powers[0]; ++i) {
        if (!benchmark(powers[i], ticks_per_ms)) {
            return EXIT_FAILURE;
        }
    }
    return EXIT_SUCCESS;
}
