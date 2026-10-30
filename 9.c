#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <math.h>
#include <limits.h>

typedef enum {
    INVALID_INPUT = 0,
    OK = 1,
    INVALID_MEMORY = 2,
    OVERFLOW = 3
} status_t;

status_t validate_base(int base) {
    if (base < 2 || base > 36)
        return INVALID_INPUT;
    return OK;
}

status_t validate_fraction(double x) {
    if (x <= 0.0 || x >= 1.0)
        return INVALID_INPUT;
    return OK;
}

status_t validate_eps(double eps) {
    if (eps <= 0.0)
        return INVALID_INPUT;
    if (eps >= 1.0)
        return INVALID_INPUT;
    return OK;
}

static long long gcd_ll(long long a, long long b) {
    while (b != 0) {
        long long t = a % b;
        a = b;
        b = t;
    }
    return a;
}


int has_finite_representation(double x, int base, double eps) {
    if (x <= 0.0 || x >= 1.0)
        return 0;
    if (base < 2 || base > 36)
        return 0;
    if (eps <= 0.0 || eps >= 1.0)
        return 0;
    const int max_digits = 15;
    long long den = 1;
    long long num = 0;
    int found = 0;
    for (int k = 1; k <= max_digits; ++k) {
        den *= 10;
        num = llround(x * (double)den);
        if (fabs(x - (double)num / (double)den) < eps) {
            found = 1;
            break;
        }
    }
    if (!found)
        return 0;
    if (num == 0)
        return 1;
    long long g = gcd_ll(num, den);
    den /= g;
    g = gcd_ll(den, base);
    while (g > 1) {
        while (den % g == 0)
            den /= g;
        g = gcd_ll(den, base);
    }
    return den == 1;
}

status_t check_fractions(int base, double eps, int count, ...) {
    if (validate_base(base) != OK)
        return INVALID_INPUT;
    if (validate_eps(eps) != OK)
        return INVALID_INPUT;
    if (count <= 0)
        return INVALID_INPUT;
    va_list ap;
    va_start(ap, count);
    printf("Base = %d, eps = %g\n", base, eps);
    for (int i = 0; i < count; ++i) {
        double x = va_arg(ap, double);
        status_t stv = validate_fraction(x);
        if (stv != OK) {
            printf("Fraction #%d: INVALID (x must be in (0, 1))\n", i + 1);
            continue;
        }
        int finite = has_finite_representation(x, base, eps);
        printf("Fraction #%d: %.10f -> %s\n",
               i + 1, x, finite ? "FINITE" : "INFINITE");
    }
    va_end(ap);
    return OK;
}

int main(void) {
    printf("Test 1: base 10\n");
    check_fractions(10, 1e-12, 6, 0.5, 0.25, 0.1, 1.0 / 3.0, 0.125, 0.2);

    printf("\nTest 2: base 2\n");
    check_fractions(2, 1e-12, 4, 0.5, 0.25, 0.1, 0.125);

    printf("\nTest 3: base 16\n");
    check_fractions(16, 1e-12, 4, 0.5, 0.0625, 0.1, 0.3);

    printf("\nTest 4: base 3\n");
    check_fractions(3, 1e-12, 4, 0.333333333333333, 0.5, 0.111111111111111, 0.25);

    printf("\nTest 5: invalid base\n");
    status_t st = check_fractions(1, 1e-12, 2, 0.5, 0.25);
    printf("status = %d\n", st);

    printf("\nTest 6: invalid eps\n");
    st = check_fractions(10, 0.0, 2, 0.5, 0.25);
    printf("status = %d\n", st);
    st = check_fractions(10, 1.5, 2, 0.5, 0.25);
    printf("status = %d\n", st);

    printf("\nTest 7: invalid count\n");
    st = check_fractions(10, 1e-12, 0);
    printf("status = %d\n", st);

    printf("\nTest 8: invalid fractions\n");
    check_fractions(10, 1e-12, 4, 0.5, 0.0, 1.0, -0.25);
    return 0;
}