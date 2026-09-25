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

status_t validate_double(const char* str, double* val){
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
    if (*val <= 1e-12)
        return EPS_TOO_SMALL;
    return OK;
}

double sum_H(int n) {
    double sum = 1;
    for (int i = 2; i <= n; i++){
        sum += 1.0 / i;
    }
    return sum;
}

int is_prime(int n) {
    if (n < 2)
        return 0;
    for (int i = 2; i * i <= n; ++i)
        if (n % i == 0)
            return 0;
    return 1;
}

status_t eLimit(double epsilon, double *res) {
    double cur = 1.0, prev = 0.0;
    unsigned long long n = 1;
    while (fabs(cur - prev) >= epsilon) {
        prev = cur;
        n *= 2;
        cur = pow((1.0 + 1.0 / n) , n);
    }
    *res = cur;
    return OK;
}

status_t eRow(double epsilon, double *res) {
    double cur = 1.0, prev = 0.0, term = 1.0;
    unsigned long long n = 1;
    while (fabs(cur - prev) >= epsilon) {
        prev = cur;
        term *= 1.0 / n;
        cur += term;
        n++;
    }
    *res = cur;
    return OK;
}

status_t eEquation(double epsilon, double *res) {
    double x = 3.0, f = 1.0, df = 0.0;
    while (fabs(f) > epsilon) {
        f = log(x) - 1;
        df = 1.0 / x;
        x = x - f / df;
    }
    *res = x;
    return OK;
}

status_t piLimit(double epsilon, double *res) {
    double cur = 4.0, prev = 0.0;
    int n = 1;
    while (fabs(cur - prev) >= epsilon) {
        prev = cur;
        cur *= (4.0 * n * (n + 1.0)) / ((2.0 * n + 1.0) * (2.0 * n + 1.0));
        ++n;
    }
    *res = cur;
    return OK;
}

status_t piRow(double epsilon, double *res) {
    double cur = 0.0, prev;
    unsigned long long n = 1;
    do {
        prev = cur;
        cur += pow(-1.0, (double)(n - 1)) / (2.0 * n - 1);
        n++;
    } while (fabs(cur - prev) >= epsilon);
    *res = 4.0 * cur;
    return OK;
}

status_t piEquation(double epsilon, double *res) {
    double a = 3.0, b = 4.0, mid = 0.0;
    while ((b - a) / 2.0 >= epsilon) {
        mid = (a + b) / 2.0;
        if (sin(mid) > 0)
            a = mid;
        else
            b = mid;
    }
    *res = (a + b) / 2.0;
    return OK;
}

status_t lnLimit(double epsilon, double *res) {
    int n = 1;
    double cur = (pow(2, 1.0 / n) - 1) * n, prev = 0;
    while (fabs(cur - prev) >= epsilon) {
        prev = cur;
        n *= 2;
        cur = n * (pow(2.0, 1.0 / n) - 1.0);
    }
    *res = cur;
    return OK;
}

status_t lnRow(double epsilon, double *res) {
    int n = 2;
    double prev = 0.0, cur = 1.0;
    while (fabs(cur - prev) >= epsilon) {
        prev = cur;
        cur += (pow(-1, n - 1) / n) * 1.0;
        n++;
    }
    *res = cur;
    return OK;
}

status_t lnEquation(double epsilon, double *res) {
    double a = 0.0, b = 3.0, mid = 0.0;
    while (fabs(b - a) >= epsilon) {
        mid = fabs(b + a) / 2;
        if (exp(mid) - 2 > 0) {
            b = mid;
        }
        else {
            a = mid;
        }
    }
    *res = mid;
    return OK;
}

status_t sqrtLimit(double epsilon, double *res) {
    double cur = -0.5, prev = 0;
    while (fabs(cur - prev) >= epsilon) {
        prev = cur;
        cur = prev - pow(prev, 2) / 2 + 1;
    }
    *res = cur;
    return OK;
}

status_t sqrtRow(double epsilon, double *res) {
    int k = -2;
    double prev= 0.0, cur = pow(2, pow(2, k));
    k--;
    while (fabs(cur - prev) >= epsilon) {
        prev = cur;
        cur *= pow(2, pow(2, k));
        k--;
    }
    *res = cur;
    return OK;
}

status_t sqrtEquation(double epsilon, double *res) {
    double a = 0.0, b = 3.0, x = 0.0;
    while (fabs(b - a) >= epsilon) {
        x = fabs(b + a) / 2;
        if (pow(x, 2) - 2 > 0) {
            b = x;
        }
        else {
            a = x;
        }
    }
    *res = x;
    return OK;
}

status_t yLimit(double epsilon, double *res) {
    double cur = 1, prev = 0;
    int n = 1;
    while (fabs(cur - prev) >= epsilon) {
        prev = cur;
        n *= 2;
        cur = sum_H(n) - log(n);
    }
    *res = cur;
    return OK;
}

status_t yRow(double epsilon, double *res) {
    double cur = 0.0;
    int k = 2;
    const long long max_iter = 1000000000;
    while (k < max_iter) {
        double s = floor(sqrt(k));
        double term = 1.0 / (s * s) - 1.0 / k;
        cur += term;
        ++k;
        if (fabs(term) < epsilon && k > 100000)
            break;
    }
    *res = cur - M_PI * M_PI / 6.0;
    return OK;
}

status_t yEquation(double epsilon, double *res) {
    double prev = 0.0, cur = 0.0;
    int t = 100, max_t = 10000, first = 1;
    while (t <= max_t) {
        double prod = 1.0;
        for (int p = 2; p <= t; ++p)
            if (is_prime(p))
                prod *= (double)(p - 1) / (double)p;
        double limit = log(t) * prod;
        if (limit <= 0.0)
            break;
        cur = -log(limit);
        if (!first && fabs(cur - prev) < epsilon)
            break;
        prev = cur;
        first = 0;
        t *= 2;
    }
    *res = cur;
    return OK;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        printf("Invalid number of arguments\n");
        return 1;
    }
    double epsilon;
    status_t st = validate_double(argv[1], &epsilon);
    if (st != OK) {
        switch (st) {
            case INVALID_INPUT: printf("Invalid input\n"); break;
            case EPS_TOO_BIG: printf("Too big\n"); break;
            case EPS_TOO_SMALL: printf("Too small\n"); break;
            case ZERO_ERROR: printf("Zero error\n"); break;
        }
        return 1;
    }
    double e1, e2, e3;
    double p1, p2, p3;
    double l1, l2, l3;
    double s1, s2, s3;
    double g1, g2, g3;
    if ((eLimit(epsilon, &e1) != OK || (eRow(epsilon, &e2) != OK) || (eEquation(epsilon, &e3) != OK))) {
        printf("Failed\n");
        return 1;
    }
    if ((piLimit(epsilon, &p1) != OK || (piRow(epsilon, &p2) != OK) || (piEquation(epsilon, &p3) != OK))) {
        printf("Failed\n");
        return 1;
    }
    if ((lnLimit(epsilon, &l1) != OK || (lnRow(epsilon, &l2) != OK) || (lnEquation(epsilon, &l3) != OK))) {
        printf("Failed\n");
        return 1;
    }
    if ((sqrtLimit(epsilon, &s1) != OK || (sqrtRow(epsilon, &s2) != OK) || (sqrtEquation(epsilon, &s3) != OK))) {
        printf("Failed\n");
        return 1;
    }
    if ((yLimit(epsilon, &g1) != OK || (yRow(epsilon, &g2) != OK) || (yEquation(epsilon, &g3) != OK))) {
        printf("Failed\n");
        return 1;
    }
    printf("e:       limit: %f; Row: %f; Equation: %f;\n", e1, e2, e3);
    printf("pi:      limit: %f; Row: %f; Equation: %f;\n", p1, p2, p3);
    printf("ln(2):   limit: %f; Row: %f; Equation: %f;\n", l1, l2, l3);
    printf("sqrt(2): limit: %f; Row: %f; Equation: %f;\n", s1, s2, s3);
    printf("gamma:   limit: %f; Row: %f; Equation: %f;\n", g1, g2, g3);
    return 0;
}