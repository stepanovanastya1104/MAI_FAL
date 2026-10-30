#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stdarg.h>
#include <limits.h>

typedef enum {
    INVALID_INPUT = 0,
    OK = 1,
    INVALID_MEMORY = 2
} status_t;

typedef struct {
    const double *coords;
    int n;
    const char *name;
} Vector;

typedef double (*NormFunc)(const double *vec, int n, void *params);

double norm_inf(const double *v, int n, void *params) {
    (void)params;
    double mx = 0.0;
    for (int i = 0; i < n; ++i) {
        double a = v[i] < 0 ? -v[i] : v[i];
        if (a > mx)
            mx = a;
    }
    return mx;
}

double norm_p(const double *v, int n, void *params) {
    int p = *(int *)params;
    if (p < 1)
        p = 2;
    double s = 0.0;
    for (int i = 0; i < n; ++i) {
        double a = v[i] < 0 ? -v[i] : v[i];
        s += pow(a, p);
    }
    return pow(s, 1.0 / (double)p);
}

double norm_A(const double *v, int n, void *params) {
    const double *A = params;
    if (A == NULL)
        return 0.0;
    double dot = 0.0;
    for (int i = 0; i < n; ++i) {
        double av = 0.0;
        for (int j = 0; j < n; ++j)
            av += A[i * n + j] * v[j];
        dot += av * v[i];
    }
    if (dot < 0) dot = 0;
    return sqrt(dot);
}

status_t find_longest(int n, int norm_count, int vec_count, ...) {
    if (n <= 0)
        return INVALID_INPUT;
    if (norm_count <= 0)
        return INVALID_INPUT;
    if (vec_count <= 0)
        return INVALID_INPUT;
    NormFunc *funcs = malloc((size_t)norm_count * sizeof(NormFunc));
    if (funcs == NULL)
        return INVALID_MEMORY;
    Vector *vecs = malloc((size_t)vec_count * sizeof(Vector));
    if (vecs == NULL) {
        free(funcs);
        return INVALID_MEMORY;
    }
    void **params = malloc((size_t)norm_count * sizeof(void *));
    if (params == NULL) {
        free(funcs);
        free(vecs);
        return INVALID_MEMORY;
    }
    va_list ap;
    va_start(ap, vec_count);
    for (int i = 0; i < norm_count; ++i)
        funcs[i] = va_arg(ap, NormFunc);
    for (int i = 0; i < vec_count; ++i) {
        vecs[i].coords = va_arg(ap, const double *);
        vecs[i].n = n;
        vecs[i].name = va_arg(ap, const char *);
    }
    for (int i = 0; i < norm_count; ++i)
        params[i] = va_arg(ap, void *);
    va_end(ap);
    for (int i = 0; i < vec_count; ++i) {
        if (vecs[i].coords == NULL || vecs[i].name == NULL) {
            free(funcs);
            free(vecs);
            free(params);
            return INVALID_INPUT;
        }
    }
    printf("All norms\n");
    for (int i = 0; i < vec_count; ++i) {
        printf("%s: ", vecs[i].name);
        for (int k = 0; k < norm_count; ++k) {
            double val = funcs[k](vecs[i].coords, n, params[k]);
            printf("%.6f ", val);
        }
        printf("\n");
    }
    printf("Longest by each norm\n");
    for (int k = 0; k < norm_count; ++k) {
        double mx = -1.0;
        for (int i = 0; i < vec_count; ++i) {
            double val = funcs[k](vecs[i].coords, n, params[k]);
            if (val > mx) mx = val;
        }
        printf("Norm #%d, max = %.6f: ", k + 1, mx);
        for (int i = 0; i < vec_count; ++i) {
            double val = funcs[k](vecs[i].coords, n, params[k]);
            if (val == mx)
                printf("%s ", vecs[i].name);
        }
        printf("\n");
    }
    free(funcs);
    free(vecs);
    free(params);
    return OK;
}

int main() {
    int n = 3;
    double v1[] = {1.0, 2.0, 3.0};
    double v2[] = {3.0, 4.0, 0.0};
    double v3[] = {0.5, 0.5, 0.5};
    double v4[] = {-5.0, 0.0, 0.0};
    double v5[] = {0.0, 0.0, 7.0};
    double v6[] = {1.0, 1.0, 1.0};
    double v7[] = {-2.0, -2.0, -2.0};
    double A[] = {
        2.0, 0.0, 0.0,
        0.0, 2.0, 0.0,
        0.0, 0.0, 2.0
    };
    int p = 2;
    status_t st = find_longest(n, 3, 7,
        norm_inf, norm_p, norm_A,
        v1, "v1",
        v2, "v2",
        v3, "v3",
        v4, "v4",
        v5, "v5",
        v6, "v6",
        v7, "v7",
        NULL, &p, A);
    if (st != OK) {
        printf("Error: %d\n", st);
        return 1;
    }
    return 0;
}