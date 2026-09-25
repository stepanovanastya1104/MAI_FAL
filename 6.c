#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <limits.h>
#include <math.h>

typedef enum {
    INVALID_INPUT = 0,
    OK = 1,
    INVALID_MEMORY = 2,
    ZERO_ERROR = 3,
    EPS_TOO_BIG = 4,
    EPS_TOO_SMALL = 5,
    UNDEFINED = 6,
    OVERFLOW = 7
} status_t;

typedef enum {
    FLAG_T1,
    FLAG_T2,
    FLAG_T3,
    FLAG_T4,
    FLAG_T5,
    FLAG_T6,
    FLAG_UNKNOWN
} flag_t;

status_t parse_flag(const char *s, flag_t *f) {
    if (s == NULL || f == NULL)
        return INVALID_INPUT;
    if (s[0] != '-' && s[0] != '/')
        return INVALID_INPUT;
    if (strlen(s) != 3)
        return INVALID_INPUT;
    if (s[1] != 't')
        return INVALID_INPUT;
    switch (s[2]) {
        case '1': *f = FLAG_T1; return OK;
        case '2': *f = FLAG_T2; return OK;
        case '3': *f = FLAG_T3; return OK;
        case '4': *f = FLAG_T4; return OK;
        case '5': *f = FLAG_T5; return OK;
        case '6': *f = FLAG_T6; return OK;
        default:  return INVALID_INPUT;
    }
}

status_t validate_double_epsilon(const char* str, double* val) {
    int flag = 0;
    if (str == NULL || val == NULL || *str == '\0')
        return INVALID_INPUT;
    int len = (int)strlen(str);
    if (str[0] == '-' || str[0] == '.')
        return INVALID_INPUT;
    for (int i = 0; i < len; i++) {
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
    if (*val <= 0.0)
        return ZERO_ERROR;
    if (*val >= 1.0)
        return EPS_TOO_BIG;
    if (*val < 1e-12)
        return EPS_TOO_SMALL;
    return OK;
}

status_t validate_double(const char* str, double* val) {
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
            if (flag) return INVALID_INPUT;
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
        k = k * 10 + *c - '0';
        ++c;
    }
    if (k == 0)
        return ZERO_ERROR;
    *n = k * fl;
    return OK;
}

status_t is_convex(int *res, int count, ...) {
    if (res == NULL || count < 3 || count > 10)
        return INVALID_INPUT;
    double x[10], y[10];
    va_list ap;
    va_start(ap, count);
    for (int i = 0; i < count; ++i) {
        x[i] = va_arg(ap, double);
        y[i] = va_arg(ap, double);
    }
    va_end(ap);
    int has_pos = 0, has_neg = 0;
    for (int i = 0; i < count; ++i) {
        int a = i;
        int b = (i + 1) % count;
        int c = (i + 2) % count;
        double cross = (x[b] - x[a]) * (y[c] - y[a]) - (y[b] - y[a]) * (x[c] - x[a]);
        if (cross > 0.0)
            has_pos = 1;
        else if (cross < 0.0)
            has_neg = 1;
    }
    *res = !(has_pos && has_neg);
    return OK;
}

status_t polynomial(double *res, double x, int n, ...) {
    if (res == NULL || n < 0)
        return INVALID_INPUT;
    va_list ap;
    va_start(ap, n);
    double result = va_arg(ap, double);
    for (int i = 1; i <= n; ++i) {
        double a = va_arg(ap, double);
        result = result * x + a;
    }
    va_end(ap);
    *res = result;
    return OK;
}

status_t find_kaprekar(int base, int count, ...) {
    if (base < 2 || base > 36 || count < 1 || count > 64)
        return INVALID_INPUT;
    va_list ap;
    va_start(ap, count);
    for (int i = 0; i < count; ++i) {
        char *s = va_arg(ap, char *);
        long long val = 0;
        int ok = 1;
        for (const char *c = s; *c != '\0'; ++c) {
            int digit;
            if (*c >= '0' && *c <= '9')
                digit = *c - '0';
            else if (*c >= 'a' && *c <= 'z')
                digit = *c - 'a' + 10;
            else if (*c >= 'A' && *c <= 'Z')
                digit = *c - 'A' + 10;
            else {
                ok = 0; break;
            }
            if (digit >= base) {
                ok = 0;
                break;
            }
            if (val > (LLONG_MAX - digit) / base) {
                ok = 0;
                break;
            }
            val = val * base + digit;
        }
        if (!ok) {
            printf("Invalid: %s\n", s);
            continue;
        }
        int is_kap = 0;
        if (val >= 1) {
            long long sq = val * val;
            char digits[64];
            int len = 0;
            while (sq > 0) {
                int d = sq % base;
                digits[len++] = (d < 10) ? ('0' + d) : ('a' + d - 10);
                sq /= base;
            }
            for (int j = 0; j < len / 2; ++j) {
                char t = digits[j];
                digits[j] = digits[len - 1 - j];
                digits[len - 1 - j] = t;
            }
            for (int split = 1; split < len && !is_kap; ++split) {
                long long left = 0, right = 0;
                for (int k = 0; k < split; ++k) {
                    int d = (digits[k] >= '0' && digits[k] <= '9') ? digits[k] - '0' : digits[k] - 'a' + 10;
                    left = left * base + d;
                }
                for (int k = split; k < len; ++k) {
                    int d = (digits[k] >= '0' && digits[k] <= '9') ? digits[k] - '0' : digits[k] - 'a' + 10;
                    right = right * base + d;
                }
                if (left + right == val)
                    is_kap = 1;
            }
        }
        if (is_kap)
            printf("%s is Kaprekar\n", s);
        else
            printf("%s is NOT Kaprekar\n", s);
    }
    va_end(ap);
    return OK;
}

status_t geo_mean(double *res, int count, ...) {
    if (res == NULL || count <= 0)
        return INVALID_INPUT;
    va_list ap;
    va_start(ap, count);
    double product = 1.0;
    for (int i = 0; i < count; ++i) {
        double x = va_arg(ap, double);
        if (x < 0.0) {
            va_end(ap);
            return INVALID_INPUT;
        }
        product *= x;
    }
    va_end(ap);
    if (product == 0.0) {
        *res = 0.0;
        return OK;
    }
    *res = pow(product, 1.0 / count);
    return OK;
}

status_t fast_pow(double *res, double x, int n) {
    if (res == NULL)
        return INVALID_INPUT;
    if (n == 0) {
        *res = 1.0;
        return OK; }
    if (n < 0) {
        if (n == INT_MIN) {
            double tmp;
            if (fast_pow(&tmp, x, INT_MIN + 1) != OK)
                return INVALID_INPUT;
            *res = 1.0 / (tmp * x);
            return OK;
        }
        double tmp;
        if (fast_pow(&tmp, x, -n) != OK)
            return INVALID_INPUT;
        *res = 1.0 / tmp;
        return OK;
    }
    if (n % 2 == 0) {
        double half;
        if (fast_pow(&half, x, n / 2) != OK)
            return INVALID_INPUT;
        *res = half * half;
        return OK;
    }
    double prev;
    if (fast_pow(&prev, x, n - 1) != OK)
        return INVALID_INPUT;
    *res = x * prev;
    return OK;
}

typedef double (*func_t)(double);

status_t dichotomy(double *res, double a, double b, double eps, func_t f) {
    if (res == NULL || f == NULL || eps <= 0.0)
        return INVALID_INPUT;
    double fa = f(a), fb = f(b);
    if (fa * fb > 0.0)
        return UNDEFINED;
    while ((b - a) > eps) {
        double mid = (a + b) / 2.0;
        double fm = f(mid);
        if (fm == 0.0) {
            *res = mid;
            return OK;
        }
        if (fa * fm < 0.0) {
            b = mid;
            fb = fm;
        }
        else {
            a = mid;
            fa = fm;
        }
    }
    *res = (a + b) / 2.0;
    return OK;
}

static double eq1(double x) { return x - 1.0; }
static double eq2(double x) { return x * x - 4.0; }
static double eq3(double x) { return 2.0 * x - 3.0; }
static double eq4(double x) { return x * x * x - 8.0; }


int run_t1(int argc, char *argv[]) {
    if (argc < 8) {
        printf("Invalid number of arguments\n"); return 1;
    }
    if ((argc - 2) % 2 != 0) {
        printf("Invalid number of coordinates\n"); return 1;
    }
    int count = (argc - 2) / 2;
    if (count < 3 || count > 10) {
        printf("Vertex count must be 3..10\n"); return 1;
    }
    double c[20];
    for (int i = 0; i < 2 * count; ++i) {
        if (validate_double(argv[2 + i], &c[i]) != OK) {
            printf("Invalid coordinate\n");
            return 1;
        }
    }
    int res = 0;
    status_t st;
    switch (count) {
        case 3:
            st = is_convex(&res, 3, c[0], c[1], c[2], c[3], c[4], c[5]); break;
        case 4:
            st = is_convex(&res, 4, c[0], c[1], c[2], c[3], c[4], c[5], c[6], c[7]); break;
        case 5:
            st = is_convex(&res, 5, c[0], c[1], c[2], c[3], c[4], c[5], c[6], c[7], c[8], c[9]); break;
        case 6:
            st = is_convex(&res, 6, c[0], c[1], c[2], c[3], c[4], c[5], c[6], c[7], c[8], c[9], c[10], c[11]); break;
        case 7:
            st = is_convex(&res, 7, c[0], c[1], c[2], c[3], c[4], c[5], c[6], c[7], c[8], c[9], c[10], c[11], c[12], c[13]); break;
        case 8:
            st = is_convex(&res, 8, c[0], c[1], c[2], c[3], c[4], c[5], c[6], c[7], c[8], c[9], c[10], c[11], c[12], c[13], c[14], c[15]); break;
        case 9:
            st = is_convex(&res, 9, c[0], c[1], c[2], c[3], c[4], c[5], c[6], c[7], c[8], c[9], c[10], c[11], c[12], c[13], c[14], c[15], c[16], c[17]); break;
        case 10:
            st = is_convex(&res, 10, c[0], c[1], c[2], c[3], c[4], c[5], c[6], c[7], c[8], c[9], c[10], c[11], c[12], c[13], c[14], c[15], c[16], c[17], c[18], c[19]); break;
        default: printf("Unsupported count\n"); return 1;
    }
    if (st != OK) {
        printf("is_convex failed\n"); return 1;
    }
    if (res)
        printf("Polygon is convex\n");
    else
        printf("Polygon is NOT convex\n");
    return 0;
}

int run_t2(int argc, char *argv[]) {
    if (argc < 5) {
        printf("Invalid number of arguments for -t2\n"); return 1;
    }
    double x;
    if (validate_double(argv[2], &x) != OK) {
        printf("Invalid x\n"); return 1;
    }
    int n;
    status_t st = validate_int(argv[3], &n);
    if (st != OK) {
        if (st == ZERO_ERROR && argv[3][0] == '0' && argv[3][1] == '\0')
            n = 0;
        else {
            printf("Invalid n\n"); return 1;
        }
    }
    if (n < 0) {
        printf("Invalid n (must be >= 0)\n"); return 1;
    }
    if (argc != 5 + n) {
        printf("Invalid number of arguments for degree %d\n", n); return 1;
    }
    if (n + 1 > 100) {
        printf("Degree too big\n"); return 1;
    }
    double coef[100];
    for (int i = 0; i < n + 1; ++i) {
        if (validate_double(argv[4 + i], &coef[i]) != OK) {
            printf("Invalid coefficient #%d\n", i + 1);
            return 1;
        }
    }
    double res = 0.0;
    switch (n) {
        case 0:
            st = polynomial(&res, x, 0, coef[0]); break;
        case 1:
            st = polynomial(&res, x, 1, coef[0], coef[1]); break;
        case 2:
            st = polynomial(&res, x, 2, coef[0], coef[1], coef[2]); break;
        case 3:
            st = polynomial(&res, x, 3, coef[0], coef[1], coef[2], coef[3]); break;
        case 4:
            st = polynomial(&res, x, 4, coef[0], coef[1], coef[2], coef[3], coef[4]); break;
        case 5:
            st = polynomial(&res, x, 5, coef[0], coef[1], coef[2], coef[3], coef[4], coef[5]); break;
        case 6:
            st = polynomial(&res, x, 6, coef[0], coef[1], coef[2], coef[3], coef[4], coef[5], coef[6]); break;
        case 7:
            st = polynomial(&res, x, 7, coef[0], coef[1], coef[2], coef[3], coef[4], coef[5], coef[6], coef[7]); break;
        case 8:
            st = polynomial(&res, x, 8, coef[0], coef[1], coef[2], coef[3], coef[4], coef[5], coef[6], coef[7], coef[8]); break;
        case 9:
            st = polynomial(&res, x, 9, coef[0], coef[1], coef[2], coef[3], coef[4], coef[5], coef[6], coef[7], coef[8], coef[9]); break;
        case 10:
            st = polynomial(&res, x, 10, coef[0], coef[1], coef[2], coef[3], coef[4], coef[5], coef[6], coef[7], coef[8], coef[9], coef[10]); break;
        default: printf("Degree > 10 not supported\n"); return 1;
    }
    if (st != OK) {
        printf("polynomial failed\n"); return 1;
    }
    printf("P(%f) = %f\n", x, res);
    return 0;
}

int run_t3(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Invalid number of arguments for -t3\n"); return 1;
    }
    int base;
    if (validate_int(argv[2], &base) != OK) {
        printf("Invalid base\n"); return 1;
    }
    if (base < 2 || base > 36) {
        printf("Base must be 2..36\n"); return 1;
    }
    int count = argc - 3;
    if (count > 20) {
        printf("Too many strings\n"); return 1;
    }
    status_t st;
    switch (count) {
        case 1: st = find_kaprekar(base, 1, argv[3]); break;
        case 2: st = find_kaprekar(base, 2, argv[3], argv[4]); break;
        case 3: st = find_kaprekar(base, 3, argv[3], argv[4], argv[5]); break;
        case 4: st = find_kaprekar(base, 4, argv[3], argv[4], argv[5], argv[6]); break;
        case 5: st = find_kaprekar(base, 5, argv[3], argv[4], argv[5], argv[6], argv[7]); break;
        default: printf("Count > 5 not supported in switch\n"); return 1;
    }
    if (st != OK) {
        printf("find_kaprekar failed\n"); return 1;
    }
    return 0;
}

int run_t4(int argc, char *argv[]) {
    if (argc < 4) { printf("Invalid number of arguments for -t4\n"); return 1; }
    int count;
    if (validate_int(argv[2], &count) != OK) {
        printf("Invalid count\n"); return 1;
    }
    if (count <= 0) {
        printf("Count must be > 0\n"); return 1;
    }
    if (argc != 3 + count) {
        printf("Invalid number of arguments for count %d\n", count); return 1;
    }
    if (count > 100) {
        printf("Count too big\n"); return 1;
    }
    double nums[100];
    for (int i = 0; i < count; ++i) {
        if (validate_double(argv[3 + i], &nums[i]) != OK) {
            printf("Invalid number #%d\n", i + 1);
            return 1;
        }
    }
    double res = 0.0;
    status_t st;
    switch (count) {
        case 1: st = geo_mean(&res, 1, nums[0]); break;
        case 2: st = geo_mean(&res, 2, nums[0], nums[1]); break;
        case 3: st = geo_mean(&res, 3, nums[0], nums[1], nums[2]); break;
        case 4: st = geo_mean(&res, 4, nums[0], nums[1], nums[2], nums[3]); break;
        case 5: st = geo_mean(&res, 5, nums[0], nums[1], nums[2], nums[3], nums[4]); break;
        default: printf("Count > 5 not supported in switch\n"); return 1;
    }
    if (st != OK) {
        printf("geo_mean failed (negative number?)\n"); return 1;
    }
    printf("GM = %f\n", res);
    return 0;
}

int run_t5(int argc, char *argv[]) {
    if (argc != 4) {
        printf("Invalid number of arguments for -t5\n"); return 1;
    }
    double x;
    if (validate_double(argv[2], &x) != OK) {
        printf("Invalid x\n"); return 1;
    }
    int n;
    status_t st = validate_int(argv[3], &n);
    if (st != OK) {
        if (st == ZERO_ERROR && argv[3][0] == '0' && argv[3][1] == '\0')
            n = 0;
        else { printf("Invalid n\n"); return 1; }
    }
    double res = 0.0;
    st = fast_pow(&res, x, n);
    if (st != OK) {
        printf("fast_pow failed\n"); return 1;
    }
    printf("%f ^ %d = %f\n", x, n, res);
    return 0;
}

int run_t6(int argc, char *argv[]) {
    if (argc != 6) {
        printf("Invalid number of arguments for -t6\n"); return 1;
    }
    double a, b, eps;
    if (validate_double(argv[2], &a) != OK) {
        printf("Invalid a\n"); return 1;
    }
    if (validate_double(argv[3], &b) != OK) {
        printf("Invalid b\n"); return 1;
    }
    if (validate_double_epsilon(argv[4], &eps) != OK) {
        printf("Invalid eps\n"); return 1;
    }
    int eq_id;
    if (validate_int(argv[5], &eq_id) != OK) {
        printf("Invalid eq_id\n"); return 1;
    }
    func_t f = NULL;
    switch (eq_id) {
        case 1: f = eq1; break;
        case 2: f = eq2; break;
        case 3: f = eq3; break;
        case 4: f = eq4; break;
        default: printf("Unknown equation %d\n", eq_id); return 1;
    }
    double root = 0.0;
    status_t st = dichotomy(&root, a, b, eps, f);
    switch (st) {
        case OK: printf("Root: %f\n", root); break;
        case UNDEFINED: printf("No root on [%f, %f]\n", a, b); break;
        default:        printf("dichotomy failed\n"); return 1;
    }
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Invalid number of arguments\n"); return 1;
    }
    flag_t flag;
    status_t st = parse_flag(argv[1], &flag);
    if (st != OK) {
        printf("Invalid flag\n"); return 1;
    }
    switch (flag) {
        case FLAG_T1: return run_t1(argc, argv);
        case FLAG_T2: return run_t2(argc, argv);
        case FLAG_T3: return run_t3(argc, argv);
        case FLAG_T4: return run_t4(argc, argv);
        case FLAG_T5: return run_t5(argc, argv);
        case FLAG_T6: return run_t6(argc, argv);
        default:      return 1;
    }
}
