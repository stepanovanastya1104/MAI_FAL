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

status_t validate_double(const char* str, double* val){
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

status_t validate_int(const char *s, int *n) {
    if ((s == NULL || n == NULL) || (*s == '\0'))
        return INVALID_INPUT;
    int k = 0, fl = 1;
    const char *c = s;
    while (*c != '\0') {
        if (*c == '-' && c == s){
            ++c;
            fl = -1;
            continue;}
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
    if (res == NULL || count < 3)
        return INVALID_INPUT;
    if (count > 10)
        return INVALID_INPUT;
    double x[10], y[10];
    va_list ap;
    va_start(ap, count);
    for (int i = 0; i < count; ++i) {
        x[i] = va_arg(ap, double);
        y[i] = va_arg(ap, double);
    }
    va_end(ap);
    int has_pos = 0;
    int has_neg = 0;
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
    if (has_pos && has_neg)
        *res = 0;
    else
        *res = 1;
    return OK;
}

int run_t1(int argc, char *argv[]) { //4 вершины для упрощения
    if (argc != 10) {
        printf("Invalid number of arguments for -t1\n");
        return 1;
    }
    double c[8];
    status_t st;
    for (int i = 0; i < 8; ++i) {
        st = validate_double(argv[2 + i], &c[i]);
        if (st != OK) {
            printf("Invalid coordinate #%d\n", i + 1);
            return 1;
        }
    }
    int res = 0;
    st = is_convex(&res, 4,
                   c[0], c[1], c[2], c[3],
                   c[4], c[5], c[6], c[7]);
    if (st != OK) {
        printf("is_convex failed\n");
        return 1;
    }
    if (res)
        printf("Polygon is convex\n");
    else
        printf("Polygon is NOT convex\n");
    return 0;
}

status_t polynomial(double *res, double x, int n, ...) {
    if (res == NULL || n < 0)
        return INVALID_INPUT;
    va_list ap;
    va_start(ap, n);
    double result = va_arg(ap, double);   /* старший коэффициент a_n */
    for (int i = 1; i <= n; ++i) {
        double a = va_arg(ap, double);
        result = result * x + a;
    }
    va_end(ap);
    *res = result;
    return OK;
}

status_t polynomial_arr(double *res, double x, int n, const double *coef) {
    if (res == NULL || coef == NULL || n < 0)
        return INVALID_INPUT;
    double result = coef[0];
    for (int i = 1; i <= n; ++i)
        result = result * x + coef[i];
    *res = result;
    return OK;
}

int run_t2(int argc, char *argv[]) {
    if (argc < 5) {
        printf("Invalid number of arguments for -t2\n");
        return 1;
    }
    double x;
    status_t st = validate_double(argv[2], &x);
    if (st != OK) {
        printf("Invalid x\n");
        return 1;
    }
    int n;
    st = validate_int(argv[3], &n);
    if (st != OK) {
        if (st == ZERO_ERROR && argv[3][0] == '0' && argv[3][1] == '\0')
            n = 0;
        else {
            printf("Invalid n\n");
            return 1;
        }
    }
    if (n < 0) {
        printf("Invalid n (must be >= 0)\n");
        return 1;
    }
    if (argc != 5 + n) {
        printf("Invalid number of arguments for degree %d\n", n);
        return 1;
    }
    double coef[100];
    if (n + 1 > 100) {
        printf("Degree too big\n");
        return 1;
    }
    for (int i = 0; i < n + 1; ++i) {
        st = validate_double(argv[4 + i], &coef[i]);
        if (st != OK) {
            printf("Invalid coefficient #%d\n", i + 1);
            return 1;
        }
    }
    double res = 0.0;
    st = polynomial_arr(&res, x, n, coef);
    if (st != OK) {
        printf("polynomial failed\n");
        return 1;
    }
    printf("P(%f) = %f\n", x, res);
    return 0;
}

status_t parse_in_base(const char *s, int base, long long *val) {
    if (s == NULL || val == NULL || *s == '\0')
        return INVALID_INPUT;
    if (base < 2 || base > 36)
        return INVALID_INPUT;
    long long result = 0;
    for (const char *c = s; *c != '\0'; ++c) {
        int digit;
        if (*c >= '0' && *c <= '9')
            digit = *c - '0';
        else if (*c >= 'a' && *c <= 'z')
            digit = *c - 'a' + 10;
        else if (*c >= 'A' && *c <= 'Z')
            digit = *c - 'A' + 10;
        else
            return INVALID_INPUT;

        if (digit >= base)
            return INVALID_INPUT;
        if (result > (LLONG_MAX - digit) / base)
            return OVERFLOW;
        result = result * base + digit;
    }
    *val = result;
    return OK;
}

int is_kaprekar(long long n, int base) {
    if (n < 1)
        return 0;
    long long sq = n * n;
    char digits[64];
    int len = 0;
    if (sq == 0) {
        digits[len++] = '0';
    } else {
        while (sq > 0) {
            int d = sq % base;
            digits[len++] = (d < 10) ? ('0' + d) : ('a' + d - 10);
            sq /= base;
        }
        for (int i = 0; i < len / 2; ++i) {
            char t = digits[i];
            digits[i] = digits[len - 1 - i];
            digits[len - 1 - i] = t;
        }
    }
    for (int split = 1; split < len; ++split) {
        long long left = 0, right = 0;
        for (int i = 0; i < split; ++i) {
            int d = (digits[i] >= '0' && digits[i] <= '9') ? digits[i] - '0' : digits[i] - 'a' + 10;
            left = left * base + d;
        }
        for (int i = split; i < len; ++i) {
            int d = (digits[i] >= '0' && digits[i] <= '9') ? digits[i] - '0' : digits[i] - 'a' + 10;
            right = right * base + d;
        }
        if (left + right == n)
            return 1;
    }
    return 0;
}

status_t find_kaprekar_arr(int base, int count, char **arr) {
    if (base < 2 || base > 36 || count < 1 || arr == NULL)
        return INVALID_INPUT;
    for (int i = 0; i < count; ++i) {
        long long val;
        status_t st = parse_in_base(arr[i], base, &val);
        if (st != OK) {
            printf("Invalid: %s\n", arr[i]);
            continue;
        }
        if (is_kaprekar(val, base))
            printf("%s is Kaprekar\n", arr[i]);
        else
            printf("%s is NOT Kaprekar\n", arr[i]);
    }
    return OK;
}

status_t find_kaprekar(int base, int count, ...) {
    char *arr[64];
    if (count > 64) return INVALID_INPUT;
    va_list ap;
    va_start(ap, count);
    for (int i = 0; i < count; ++i)
        arr[i] = va_arg(ap, char *);
    va_end(ap);
    return find_kaprekar_arr(base, count, arr);
}

int run_t3(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Invalid number of arguments for -t3\n");
        return 1;
    }
    int base;
    status_t st = validate_int(argv[2], &base);
    if (st != OK) {
        printf("Invalid base\n");
        return 1;
    }
    if (base < 2 || base > 36) {
        printf("Base must be 2..36\n");
        return 1;
    }
    int count = argc - 3;
    st = find_kaprekar_arr(base, count, argv + 3);
    if (st != OK) {
        printf("find_kaprekar failed\n");
        return 1;
    }
    return 0;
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

status_t geo_mean_arr(double *res, int count, const double *arr) {
    if (res == NULL || arr == NULL || count <= 0)
        return INVALID_INPUT;
    double product = 1.0;
    for (int i = 0; i < count; ++i) {
        if (arr[i] < 0.0)
            return INVALID_INPUT;
        product *= arr[i];
    }
    if (product == 0.0) {
        *res = 0.0;
        return OK;
    }
    *res = pow(product, 1.0 / count);
    return OK;
}

int run_t4(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Invalid number of arguments for -t4\n");
        return 1;
    }
    int count;
    status_t st = validate_int(argv[2], &count);
    if (st != OK) {
        printf("Invalid count\n");
        return 1;
    }
    if (count <= 0) {
        printf("Count must be > 0\n");
        return 1;
    }
    if (argc != 3 + count) {
        printf("Invalid number of arguments for count %d\n", count);
        return 1;
    }
    double nums[100];
    if (count > 100) {
        printf("Count too big\n");
        return 1;
    }
    for (int i = 0; i < count; ++i) {
        st = validate_double(argv[3 + i], &nums[i]);
        if (st != OK) {
            printf("Invalid number #%d\n", i + 1);
            return 1;
        }
    }
    double res = 0.0;
    st = geo_mean_arr(&res, count, nums);
    if (st != OK) {
        printf("geo_mean failed (negative number?)\n");
        return 1;
    }
    printf("GM = %f\n", res);
    return 0;
}

status_t fast_pow(double *res, double x, int n) {
    if (res == NULL)
        return INVALID_INPUT;
    if (n == 0) {
        *res = 1.0;
        return OK;
    }
    if (n < 0) {
        if (n == INT_MIN) {
            double tmp;
            status_t st = fast_pow(&tmp, x, INT_MIN + 1);
            if (st != OK)
                return st;
            *res = 1.0 / (tmp * x);
            return OK;
        }
        double tmp;
        status_t st = fast_pow(&tmp, x, -n);
        if (st != OK)
            return st;
        *res = 1.0 / tmp;
        return OK;
    }
    if (n % 2 == 0) {
        double half;
        status_t st = fast_pow(&half, x, n / 2);
        if (st != OK)
            return st;
        *res = half * half;
        return OK;
    }
    double prev;
    status_t st = fast_pow(&prev, x, n - 1);
    if (st != OK)
        return st;
    *res = x * prev;
    return OK;
}

int run_t5(int argc, char *argv[]) {
    if (argc != 4) {
        printf("Invalid number of arguments for -t5\n");
        return 1;
    }
    double x;
    status_t st = validate_double(argv[2], &x);
    if (st != OK) {
        printf("Invalid x\n");
        return 1;
    }
    int n;
    st = validate_int(argv[3], &n);
    if (st != OK) {
        if (st == ZERO_ERROR && argv[3][0] == '0' && argv[3][1] == '\0')
            n = 0;
        else {
            printf("Invalid n\n");
            return 1;
        }
    }
    double res = 0.0;
    st = fast_pow(&res, x, n);
    if (st != OK) {
        printf("fast_pow failed\n");
        return 1;
    }
    printf("%f ^ %d = %f\n", x, n, res);
    return 0;
}

typedef double (*func_t)(double);

status_t dichotomy(double *res, double a, double b, double eps, func_t f) {
    if (res == NULL || f == NULL || eps <= 0.0)
        return INVALID_INPUT;
    double fa = f(a);
    double fb = f(b);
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
        } else {
            a = mid;
            fa = fm;
        }
    }
    *res = (a + b) / 2.0;
    return OK;
}

static double eq1(double x) { return x * x - 2.0; }
static double eq2(double x) { return cos(x) - x; }
static double eq3(double x) { return x * x * x - x - 2.0;}
static double eq4(double x) { return exp(x) - 3.0; }

int run_t6(int argc, char *argv[]) {
    if (argc != 6) {
        printf("Invalid number of arguments for -t6\n");
        return 1;
    }
    double a, b, eps;
    status_t st;
    st = validate_double(argv[2], &a);
    if (st != OK) {
        printf("Invalid a\n"); return 1;
    }
    st = validate_double(argv[3], &b);
    if (st != OK) {
        printf("Invalid b\n"); return 1;
    }
    st = validate_double_epsilon(argv[4], &eps);
    if (st != OK) {
        printf("Invalid eps\n"); return 1;
    }
    int eq_id;
    st = validate_int(argv[5], &eq_id);
    if (st != OK) {
        printf("Invalid eq_id\n"); return 1;
    }
    func_t f = NULL;
    switch (eq_id) {
        case 1: f = eq1; break;
        case 2: f = eq2; break;
        case 3: f = eq3; break;
        case 4: f = eq4; break;
        default:
            printf("Unknown equation %d\n", eq_id);
            return 1;
    }
    double root = 0.0;
    st = dichotomy(&root, a, b, eps, f);
    switch (st) {
        case OK:
            printf("Root: %f\n", root);
            break;
        case UNDEFINED:
            printf("No root on [%f, %f]\n", a, b);
            break;
        default:
            printf("dichotomy failed\n");
            return 1;
    }
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Invalid number of arguments\n");
        return 1;
    }
    flag_t flag;
    status_t st = parse_flag(argv[1], &flag);
    if (st != OK) {
        printf("Invalid flag\n");
        return 1;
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