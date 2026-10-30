#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>
#include <limits.h>

typedef enum {
    INVALID_INPUT = 0,
    OK = 1,
    INVALID_MEMORY = 2,
    ZERO_ERROR = 3,
    EPS_TOO_BIG = 4,
    EPS_TOO_SMALL = 5,
    OVERFLOW = 6
} status_t;

status_t validate_double_epsilon(const char *str, double *val) {
    int flag = 0;
    if (str == NULL || val == NULL || *str == '\0')
        return INVALID_INPUT;
    int len = (int)strlen(str);
    if (str[0] == '-' || str[0] == '.')
        return INVALID_INPUT;
    for (int i = 0; i < len; i++) {
        if (str[i] == '.') {
            if (flag) return INVALID_INPUT;
            flag = 1;
        } else if (!(str[i] >= '0' && str[i] <= '9')) {
            return INVALID_INPUT;
        }
    }
    if (sscanf(str, "%lf", val) != 1)
        return INVALID_INPUT;
    if (*val <= 0.0) return ZERO_ERROR;
    if (*val >= 1.0) return EPS_TOO_BIG;
    if (*val < 1e-12) return EPS_TOO_SMALL;
    return OK;
}

status_t validate_double(const char *str, double *val) {
    int flag = 0;
    if (str == NULL || val == NULL || *str == '\0')
        return INVALID_INPUT;
    int len = (int)strlen(str);
    if (str[0] == '.')
        return INVALID_INPUT;
    int d = 0;
    if (str[0] == '-') d++;
    for (int i = d; i < len; i++) {
        if (str[i] == '.') {
            if (flag)
                return INVALID_INPUT;
            flag = 1;
        } else if (!(str[i] >= '0' && str[i] <= '9')) {
            return INVALID_INPUT;
        }
    }
    if (sscanf(str, "%lf", val) != 1)
        return INVALID_INPUT;
    if (*val < -1e12 || *val > 1e12)
        return INVALID_INPUT;
    return OK;
}

status_t validate_int(const char *s, int *n) {
    if (s == NULL || n == NULL || *s == '\0')
        return INVALID_INPUT;
    int k = 0, fl = 1;
    const char *c = s;
    while (*c != '\0') {
        if (*c == '-' && c == s) {
            ++c;
            fl = -1;
            continue;
        }
        if (*c < '0' || *c > '9')
            return INVALID_INPUT;
        if (k > (INT_MAX - (*c - '0')) / 10)
            return OVERFLOW;
        k = k * 10 + (*c - '0');
        ++c;
    }
    if (k == 0) return ZERO_ERROR;
    *n = k * fl;
    return OK;
}

status_t validate_eps_value(double eps) {
    if (eps <= 0.0)
        return ZERO_ERROR;
    if (eps >= 1.0)
        return EPS_TOO_BIG;
    if (eps < 1e-12)
        return EPS_TOO_SMALL;
    return OK;
}

status_t taylor_shift(double eps, double a, double **out_coef, int n, ...){
    if (out_coef == NULL)
        return INVALID_INPUT;
    if (n < 0)
        return INVALID_INPUT;
    status_t st = validate_eps_value(eps);
    if (st != OK)
        return st;
    *out_coef = NULL;
    int cnt = n + 1;
    double *f = malloc((size_t)cnt * sizeof(double));
    if (f == NULL)
        return INVALID_MEMORY;
    va_list ap;
    va_start(ap, n);
    for (int i = 0; i <= n; ++i)
        f[i] = va_arg(ap, double);
    va_end(ap);
    double *g = malloc((size_t)cnt * sizeof(double));
    if (g == NULL) {
        free(f);
        return INVALID_MEMORY;
    }
    double *b = malloc((size_t)cnt * sizeof(double));
    if (b == NULL) {
        free(f);
        free(g);
        return INVALID_MEMORY;
    }
    for (int k = 0; k <= n; ++k) {
        b[n] = f[n];
        for (int i = n - 1; i >= 0; --i)
            b[i] = f[i] + a * b[i + 1];
        g[k] = b[0];
        for (int i = 0; i <= n - 1; ++i)
            f[i] = b[i + 1];
        f[n] = 0.0;
    }
    if (fabs(g[n]) < eps)
        g[n] = 0.0;
    free(f);
    free(b);
    *out_coef = g;
    return OK;
}

status_t parse_eps(const char *s, double *eps) {
    return validate_double_epsilon(s, eps);
}

status_t parse_a(const char *s, double *a) {
    return validate_double(s, a);
}

status_t parse_n(const char *s, int *n) {
    status_t st = validate_int(s, n);
    if (st == ZERO_ERROR) {
        *n = 0;
        return OK;
    }
    return st;
}

int main() { {
        double eps, a;
        int n;
        status_t st = parse_eps("0.000001", &eps);
        if (st != OK) {
            printf("Invalid eps\n"); return 1;
        }
        st = parse_a("1", &a);
        if (st != OK) {
            printf("Invalid a\n"); return 1;
        }
        st = parse_n("2", &n);
        if (st != OK) {
            printf("Invalid n\n"); return 1;
        }
        printf("Test 1: f(x) = 1 + 2x + 3x^2, a = 1\n");
        double *g = NULL;
        st = taylor_shift(eps, a, &g, n, 1.0, 2.0, 3.0);
        if (st == OK) {
            printf("g0 = %.6f, g1 = %.6f, g2 = %.6f\n", g[0], g[1], g[2]);
            free(g);
        } else {
            printf("status = %d\n", st);
        }
    }
    {
        double eps, a;
        int n;
        parse_eps("0.000001", &eps);
        parse_a("2", &a);
        parse_n("2", &n);
        printf("\nTest 2: f(x) = x^2, a = 2\n");
        double *g = NULL;
        status_t st = taylor_shift(eps, a, &g, n, 0.0, 0.0, 1.0);
        if (st == OK) {
            printf("g0 = %.6f, g1 = %.6f, g2 = %.6f\n", g[0], g[1], g[2]);
            free(g);
        }
    }
    {
        double eps, a;
        int n;
        parse_eps("0.000001", &eps);
        parse_a("3", &a);
        parse_n("0", &n);
        printf("\nTest 3: f(x) = 5, a = 3\n");
        double *g = NULL;
        status_t st = taylor_shift(eps, a, &g, n, 5.0);
        if (st == OK) {
            printf("g0 = %.6f\n", g[0]);
            free(g);
        }
    }
    {
        double eps, a;
        int n;
        parse_eps("0.000001", &eps);
        parse_a("1", &a);
        parse_n("3", &n);
        printf("\nTest 4: f(x) = x^3 - 2x^2 + x - 5, a = 1\n");
        double *g = NULL;
        status_t st = taylor_shift(eps, a, &g, n, -5.0, 1.0, -2.0, 1.0);
        if (st == OK) {
            printf("g0 = %.6f, g1 = %.6f, g2 = %.6f, g3 = %.6f\n",
                   g[0], g[1], g[2], g[3]);
            free(g);
        }
    }
    {
        double eps, a;
        int n;
        parse_eps("0.000001", &eps);
        parse_a("1", &a);
        parse_n("4", &n);
        printf("\nTest 5: f(x) = x^4, a = 1\n");
        double *g = NULL;
        status_t st = taylor_shift(eps, a, &g, n, 0.0, 0.0, 0.0, 0.0, 1.0);
        if (st == OK) {
            printf("g0..g4 = %.6f %.6f %.6f %.6f %.6f\n",
                   g[0], g[1], g[2], g[3], g[4]);
            free(g);
        }
    }
    printf("\nTest 6: validate eps\n"); {
        double eps;
        status_t st = parse_eps("0", &eps);
        printf("eps=0     -> status %d\n", st);
        st = parse_eps("1.5", &eps);
        printf("eps=1.5   -> status %d\n", st);
        st = parse_eps("0.5", &eps);
        printf("eps=0.5   -> status %d (ok)\n", st);
    }
    printf("\nTest 7: validate a\n"); {
        double a;
        status_t st = parse_a("1.5", &a);
        printf("a=1.5    -> status %d\n", st);
        st = parse_a("-3.5", &a);
        printf("a=-3.5   -> status %d\n", st);

        st = parse_a("abc", &a);
        printf("a=abc    -> status %d\n", st);
    }
    printf("\nTest 8: validate n\n");
    {
        int n;
        status_t st = parse_n("0", &n);
        printf("n=0      -> status %d, n = %d\n", st, n);
        st = parse_n("5", &n);
        printf("n=5      -> status %d, n = %d\n", st, n);
        st = parse_n("-1", &n);
        printf("n=-1     -> status %d\n", st);
    }
    printf("\nTest 9: invalid out / n\n");
    {
        double *g = NULL;
        status_t st = taylor_shift(0.000001, 1.0, NULL, 2, 1.0, 2.0, 3.0);
        printf("out=NULL -> status %d\n", st);
        st = taylor_shift(0.000001, 1.0, &g, -1);
        printf("n=-1     -> status %d\n", st);
        st = taylor_shift(0.0, 1.0, &g, 2, 1.0, 2.0, 3.0);
        printf("eps=0    -> status %d\n", st);
    }
    return 0;
}