#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <string.h>
#include <math.h>

typedef enum {
    INVALID_INPUT = 0,
    OK = 1,
    INVALID_MEMORY = 2,
    ZERO_ERROR = 3,
    EPS_TOO_BIG = 4,
    EPS_TOO_SMALL = 5,
    UNDEFINED = 6
} status_t;

status_t validate_double_epsilon(const char* str, double* val){
    int flag = 0;
    if (str == NULL || val == NULL || *str == '\0')
        return INVALID_INPUT;
    int len = (int)strlen(str);
    if (str[0] == '-' || str[0] == '.')
        return INVALID_INPUT;
    for(int i = 0; i < len; i++){
        if (str[i] == '.') {
            if (flag){
                return INVALID_INPUT;
            }
            flag = 1;
        }
        else if(!(str[i] >= '0' && str[i] <= '9')){
            return INVALID_INPUT;
        }
    }
    if (sscanf(str, "%lf", val) != 1)
        return INVALID_INPUT;
    if (*val <= 0.0)
        return ZERO_ERROR;
    if (*val >= 1.0)
        return EPS_TOO_BIG;
    if (*val < 1e-12)
        return EPS_TOO_SMALL;
    return OK;
}

status_t validate_x(const char* str, double* val){
    int flag = 0;
    if (str == NULL || val == NULL || *str == '\0')
        return INVALID_INPUT;
    int len = (int)strlen(str);
    if (str[0] == '.')
        return INVALID_INPUT;
    int d = 0;
    if (str[0] == '-')
        d++;
    for(int i = 0 + d; i < len; i++){
        if (str[i] == '.') {
            if (flag){
                return INVALID_INPUT;
            }
            flag = 1;
        }
        else if(!(str[i] >= '0' && str[i] <= '9')){
            return INVALID_INPUT;
        }
    }
    if (sscanf(str, "%lf", val) != 1)
        return INVALID_INPUT;
    if (*val < -1e12)
        return INVALID_INPUT;
    if (*val > 1e12)
        return INVALID_INPUT;
    return OK;
}

status_t sum_a(double x, double eps, double *res) {
    double sum = 0.0, term = 1.0;
    int n = 0;
    const int max_iter = 100000;
    while (fabs(term) >= eps && n < max_iter) {
        sum += term;
        n++;
        term *= x / n;
    }
    if (n >= max_iter)
        return UNDEFINED;
    *res = sum;
    return OK;
}

status_t sum_b(double x, double eps, double *res) {
    double sum = 0.0, term = 1.0;
    int n = 0;
    const int max_iter = 100000;
    while (fabs(term) >= eps && n < max_iter) {
        sum += term;
        n++;
        term *= (-x * x) / ((2.0 * n - 1.0) * (2.0 * n));
    }
    if (n >= max_iter)
        return UNDEFINED;
    *res = sum;
    return OK;
}

status_t sum_c(double x, double eps, double *res) {
    if (fabs(x) >= 1.0)
        return UNDEFINED;
    double sum = 0.0, term = 1.0;
    int n = 0;
    const int max_iter = 100000;
    while (fabs(term) >= eps && n < max_iter) {
        sum += term;
        n++;
        double n1 = n;
        term *= 27.0 * n1 * n1 * n1 * x * x / ((3.0 * n1 - 2.0) * (3.0 * n1 - 1.0) * (3.0 * n1));
    }
    if (n >= max_iter)
        return UNDEFINED;
    *res = sum;
    return OK;
}

status_t sum_d(double x, double eps, double *res) {
    if (fabs(x) >= 1.0)
        return UNDEFINED;
    double term = -x * x / 2.0;
    double sum = term;
    int n = 1;
    const int max_iter = 100000;
    while (fabs(term) >= eps && n < max_iter) {
        n++;
        term *= (-x * x) * (2.0 * n - 1.0) / (2.0 * n);
        sum += term;
    }
    if (n >= max_iter)
        return UNDEFINED;
    *res = sum;
    return OK;
}

status_t integral_a(double eps, double *res) {
    int n = 10;
    double prev = 0.0;
    while (n < 1000000) {
        double h = 1.0 / n;
        double s = 0.0;
        for (int i = 0; i <= n; ++i) {
            double x = i * h;
            double fx;
            if (x == 0.0)
                fx = 1.0;
            else
                fx = log(1.0 + x) / x;
            if (i == 0 || i == n)
                s += fx / 2.0;
            else
                s += fx;
        }
        s *= h;
        if (n > 10 && fabs(s - prev) < eps) {
            *res = s;
            return OK;
        }
        prev = s;
        n *= 2;
    }
    *res = prev;
    return UNDEFINED;
}

status_t integral_b(double eps, double *res) {
    int n = 10;
    double prev = 0.0;
    while (n < 1000000) {
        double h = 1.0 / n;
        double s = 0.0;
        for (int i = 0; i <= n; ++i) {
            double x = i * h;
            double fx = exp(-x * x / 2.0);
            if (i == 0 || i == n)
                s += fx / 2.0;
            else
                s += fx;
        }
        s *= h;
        if (n > 10 && fabs(s - prev) < eps) {
            *res = s;
            return OK;
        }
        prev = s;
        n *= 2;
    }
    *res = prev;
    return UNDEFINED;
}

status_t integral_c(double eps, double *res) {
    int n = 10;
    double prev = 0.0;
    while (n < 1000000) {
        double h = 1.0 / n;
        double s = 0.0;
        for (int i = 0; i <= n; ++i) {
            double x = i * h;
            double fx;
            if (x >= 1.0)
                fx = 0.0;
            else
                fx = log(1.0 / (1.0 - x));
            if (i == 0 || i == n)
                s += fx / 2.0;
            else
                s += fx;
        }
        s *= h;
        if (n > 10 && fabs(s - prev) < eps) {
            *res = s;
            return OK;
        }
        prev = s;
        n *= 2;
    }
    *res = prev;
    return UNDEFINED;
}

status_t integral_d(double eps, double *res) {
    int n = 10;
    double prev = 0.0;
    while (n < 1000000) {
        double h = 1.0 / n;
        double s = 0.0;
        for (int i = 0; i <= n; ++i) {
            double x = i * h;
            double fx;
            if (x == 0.0)
                fx = 1.0;
            else
                fx = pow(x, x);
            if (i == 0 || i == n)
                s += fx / 2.0;
            else
                s += fx;
        }
        s *= h;
        if (n > 10 && fabs(s - prev) < eps) {
            *res = s;
            return OK;
        }
        prev = s;
        n *= 2;
    }
    *res = prev;
    return UNDEFINED;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Invalid number of arguments\n");
        return 1;
    }
    double eps, x;
    status_t st = validate_double_epsilon(argv[1], &eps);
    if (st != OK) {
        switch (st) {
            case INVALID_INPUT: printf("Invalid eps\n");    break;
            case ZERO_ERROR:    printf("Eps is zero\n");    break;
            case EPS_TOO_BIG:   printf("Eps too big\n");    break;
            case EPS_TOO_SMALL: printf("Eps too small\n");  break;
            default:            printf("Unknown error\n");  break;
        }
        return 1;
    }
    st = validate_x(argv[2], &x);
    if (st != OK) {
        printf("Invalid x\n");
        return 1;
    }
    double res;
    st = sum_a(x, eps, &res);
    switch (st) {
        case OK:        printf("Sum a: %f\n", res); break;
        case UNDEFINED: printf("Sum a: not converged\n"); break;
        default:        return 1;
    }
    st = sum_b(x, eps, &res);
    switch (st) {
        case OK:        printf("Sum b: %f\n", res); break;
        case UNDEFINED: printf("Sum b: not converged\n"); break;
        default:        return 1;
    }
    st = sum_c(x, eps, &res);
    switch (st) {
        case OK:        printf("Sum c: %f\n", res); break;
        case UNDEFINED: printf("Sum c: not converged\n"); break;
        default:        return 1;
    }
    st = sum_d(x, eps, &res);
    switch (st) {
        case OK:        printf("Sum d: %f\n", res); break;
        case UNDEFINED: printf("Sum d: not converged\n"); break;
        default:        return 1;
    }

    st = integral_a(eps, &res);
    switch (st) {
        case OK:        printf("Integral a: %f\n", res); break;
        case UNDEFINED: printf("Integral a: not converged\n"); break;
        default:        return 1;
    }
    st = integral_b(eps, &res);
    switch (st) {
        case OK:        printf("Integral b: %f\n", res); break;
        case UNDEFINED: printf("Integral b: not converged\n"); break;
        default:        return 1;
    }
    st = integral_c(eps, &res);
    switch (st) {
        case OK:        printf("Integral c: %f\n", res); break;
        case UNDEFINED: printf("Integral c: not converged\n"); break;
        default:        return 1;
    }
    st = integral_d(eps, &res);
    switch (st) {
        case OK:        printf("Integral d: %f\n", res); break;
        case UNDEFINED: printf("Integral d: not converged\n"); break;
        default:        return 1;
    }
    return 0;
}