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
    OVERFLOW = 6
} status_t;

typedef enum {
    FLAG_Q = 'q',
    FLAG_M = 'm',
    FLAG_T = 't',
    FLAG_UNKNOWN = 0
} flag_t;

typedef enum {
    TWO_ROOT,
    ONE_ROOT,
    NO_ROOT,
    INFINITE_ROOTS,
    LINEAR
} root_t;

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

status_t parse_flag(const char *s, flag_t *f) {
    if ((s == NULL || f == NULL) || (*s == '\0'))
        return INVALID_INPUT;
    if (s[0] != '-' && s[0] != '/')
        return INVALID_INPUT;
    if (s[1] == '\0' || s[2] != '\0')
        return INVALID_INPUT;
    switch (s[1]) {
        case 'q': *f = FLAG_Q; return OK;
        case 'm': *f = FLAG_M; return OK;
        case 't': *f = FLAG_T; return OK;
        default: return INVALID_INPUT;
    }
}

int is_equal(double a, double b, double epsilon) {
    return fabs(a - b) < epsilon;
}

root_t solve_quadratic(double a, double b, double c, double epsilon, double* x1, double* x2) {
    if (is_equal(a, 0.0, epsilon)) {
        if (is_equal(b, 0.0, epsilon)) {
            if (is_equal(c, 0.0, epsilon))
                return INFINITE_ROOTS;
            return NO_ROOT;
        }
        *x1 = -c / b;
        return LINEAR;
    }
    double d = b * b - 4.0 * a * c;
    if (is_equal(d, 0.0, epsilon)) {
        *x1 = -b / (2.0 * a);
        return ONE_ROOT;
    }
    if (d > 0) {
        double sd = sqrt(d);
        *x1 = (-b + sd) / (2.0 * a);
        *x2 = (-b - sd) / (2.0 * a);
        return TWO_ROOT;
    }
    return NO_ROOT;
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

int main(int argc, char* argv[]) {
    if (argc <= 2) {
        printf("Invalid input\n");
        return 1;
    }
    flag_t flag;
    status_t st = parse_flag(argv[1], &flag);
    if (!st) {
        printf("Invalid flag\n");
        return 1;
    }
    switch (flag) {
        case FLAG_Q: {
            if (argc != 6) {
                printf("Invalid input\n");
                return 1;
            }
            double ep, a, b, c;
            status_t st1 = validate_double_epsilon(argv[2], &ep),
            st2 = validate_double(argv[3], &a),
            st3 = validate_double(argv[4], &b),
            st4 = validate_double(argv[5], &c);
            if ((st1 != OK) || (st2 != OK) || (st3 != OK) || (st4 != OK)) {
                printf("Invalid input\n");
                return 1;
            }
            double pa[6], pb[6], pc[6];
            pa[0]=a; pb[0]=b; pc[0]=c;
            pa[1]=a; pb[1]=c; pc[1]=b;
            pa[2]=b; pb[2]=a; pc[2]=c;
            pa[3]=b; pb[3]=c; pc[3]=a;
            pa[4]=c; pb[4]=a; pc[4]=b;
            pa[5]=c; pb[5]=b; pc[5]=a;
            for (int i = 0; i < 6; ++i) {
                int dup = 0;
                for (int j = 0; j < i; ++j) {
                    if (is_equal(pa[i], pa[j], ep) &&
                        is_equal(pb[i], pb[j], ep) &&
                        is_equal(pc[i], pc[j], ep)) {
                        dup = 1;
                        break;}
                }
                if (dup)
                    continue;
                double x1, x2;
                root_t st_root = solve_quadratic(pa[i], pb[i], pc[i], ep, &x1, &x2);
                switch (st_root) {
                    case NO_ROOT:
                        printf("No solutions: a:%lf b:%lf c:%lf\n", pa[i], pb[i], pc[i]);
                        break;
                    case ONE_ROOT:
                        printf("One solution: a:%lf b:%lf c:%lf: x = %lf\n", pa[i], pb[i], pc[i], x1);
                        break;
                    case LINEAR:
                        printf("Linear - one solution: a:%lf b:%lf c:%lf: x = %lf\n", pa[i], pb[i], pc[i], x1);
                        break;
                    case TWO_ROOT:
                        printf("Two solutions: a:%lf b:%lf c:%lf: x1 = %lf, x2 = %lf\n", pa[i], pb[i], pc[i], x1, x2);
                        break;
                    case INFINITE_ROOTS:
                        printf("Infinitely solutions: a:%lf b:%lf c:%lf\n", pa[i], pb[i], pc[i]);
                        break;
                }
            }
            break;
        }
        case FLAG_M: {
            if (argc != 4) {
                printf("Invalid input\n");
                return 1;
            }
            int a, b;
            status_t st1 = validate_int(argv[2], &a), st2 = validate_int(argv[3], &b);
            if ((st1 != OK) || (st2 != OK)) {
                if ((st1 == ZERO_ERROR) || (st2 == ZERO_ERROR))
                    printf("Zero error\n");
                else
                    printf("Invalid input\n");
                return 1;
            }
            if (a % b == 0)
                printf("The first number is a multiple of the second\n");
            else
                printf("The first number is not a multiple of the second\n");
            break;
        }
        case FLAG_T: {
            if (argc != 6) {
                printf("Invalid input\n");
                return 1;
            }
            double ep, a, b, c;
            status_t st1 = validate_double_epsilon(argv[2], &ep),
            st2 = validate_double(argv[3], &a),
            st3 = validate_double(argv[4], &b),
            st4 = validate_double(argv[5], &c);
            if ((st1 != OK) || (st2 != OK) || (st3 != OK) || (st4 != OK) || (a <= 0 || b <= 0 || c <= 0)) {
                printf("Invalid input\n");
                return 1;
            }
            double mx = a, m1 = b, m2 = c;
            if (b > mx) {
                mx = b;
                m1 = a;
                m2 = c;
            }
            if (c > mx) {
                mx = c;
                m1 = a;
                m2 = b;
            }
            double g = mx * mx;
            double k = m1 * m1 + m2 * m2;
            if (is_equal(g, k, ep))
                printf("Yes, right triangle\n");
            else
                printf("No, not a right triangle\n");
            break;
        }
        default: return 1;
    }
    return 0;
}
