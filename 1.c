#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

typedef enum {
    INVALID_INPUT = 0,
    OK = 1,
    INVALID_MEMORY = 2,
    OVERFLOW = 3,
    ZERO_ERROR = 4,
    UNDEFINED = 5
} status_t;

typedef enum {
    FLAG_H = 'h',
    FLAG_P = 'p',
    FLAG_S = 's',
    FLAG_E = 'e',
    FLAG_A = 'a',
    FLAG_F = 'f',
    FLAG_UNKNOWN = 0
} flag_t;

typedef enum {
    PRIME,
    COMPOSITE,
    NOT_DEFINED
} prime_t;

status_t validate_int(const char *s, int *n) {
    if ((s == NULL || n == NULL) || (*s == '\0'))
        return INVALID_INPUT;
    int k = 0;
    const char *c = s;
    while (*c != '\0') {
        if (*c < '0' || *c > '9')
            return INVALID_INPUT;
        if (k > (INT_MAX - (*c - '0')) / 10)
            return OVERFLOW;
        k = k * 10 + *c - '0';
        ++c;
    }
    *n = k;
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
        case 'h': *f = FLAG_H; return OK;
        case 'p': *f = FLAG_P; return OK;
        case 's': *f = FLAG_S; return OK;
        case 'e': *f = FLAG_E; return OK;
        case 'a': *f = FLAG_A; return OK;
        case 'f': *f = FLAG_F; return OK;
        default: return INVALID_INPUT;
    }
}

status_t option_h(const int *x, int *arr, int *count) {
    if (*x == 0)
        return ZERO_ERROR;
    int cnt = 0;
    for (int i = 1; i < 101; ++i) {
        if (i % *x == 0) {
            arr[cnt] = i;
            ++cnt;
        }
    }
    *count = cnt;
    if (cnt == 0)
        return UNDEFINED;
    return OK;
}

status_t option_p(const int *x, prime_t *result) {
    if (*x == 0 || *x == 1) {
        *result = NOT_DEFINED;
        return OK;
    }
    int cnt = 0, i = 2;
    while (i * i <= *x) {
        if (*x % i == 0)
            ++cnt;
        ++i;
    }
    if (cnt == 0)
        *result = PRIME;
    else
        *result = COMPOSITE;
    return OK;
}

status_t option_s(const int *x, char *digits, int *len) {
    int value = *x;
    int i = 0;
    if (value == 0) {
        digits[i++] = '0';
    } else {
        while (value > 0) {
            int sym = value % 16;
            if (sym < 10)
                digits[i++] = (char)(sym + '0');
            else
                digits[i++] = (char)(sym - 10 + 'A');
            value /= 16;
        }
    }
    *len = i;
    return OK;
}

status_t option_e(const int *x, long long table[10][10], int *n) {
    if (*x < 1 || *x > 10)
        return UNDEFINED;
    for (int i = 0; i < 10; ++i) {
        long long t = i + 1;
        for (int j = 0; j < *x; ++j) {
            table[i][j] = t;
            t *= (i + 1);
        }
    }
    *n = *x;
    return OK;
}

status_t option_a(const int *x, unsigned long long *sum) {
    if (*x < 1)
        return ZERO_ERROR;
    unsigned long long ans = 0;
    for (int i = 1; i <= *x; ++i) {
        if (ans > ULLONG_MAX - i)
            return OVERFLOW;
        ans += i;
    }
    *sum = ans;
    return OK;
}

status_t option_f(const int *x, unsigned long long *fact) {
    unsigned long long ans = 1;
    for (int i = 1; i <= *x; ++i) {
        if (ans > ULLONG_MAX / (unsigned long long)i)
            return OVERFLOW;
        ans *= (unsigned long long)i;
    }
    *fact = ans;
    return OK;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        printf("Invalid number of arguments\n");
        return 1;
    }
    int n;
    flag_t flag;
    status_t st = validate_int(argv[1], &n);
    if (st != OK) {
        switch (st) {
            case INVALID_INPUT: printf("Invalid input\n"); break;
            case OVERFLOW: printf("Overflow\n"); break;
        }
        return 1;
    }
    st = parse_flag(argv[2], &flag);
    if (st != OK) {
        printf("Invalid flag\n");
        return 1;
    }
    switch (flag) {
        case FLAG_H: {
            int arr[100];
            int count = 0;
            status_t st1 = option_h(&n, arr, &count);
            switch (st1) {
                case ZERO_ERROR:
                    printf("Not defined\n");
                    return 1;
                case UNDEFINED:
                    printf("Nothing was found\n");
                    break;
                case OK:
                    for (int i = 0; i < count; ++i)
                        printf("%d ", arr[i]);
                    printf("\n");
                    break;}
            break;}
        case FLAG_P: {
            prime_t result;
            status_t st1 = option_p(&n, &result);
            if (st1 != OK)
                return 1;
            switch (result) {
                case PRIME:
                    printf("%d - prime number\n", n);
                    break;
                case COMPOSITE:
                    printf("%d - non-prime number\n", n);
                    break;
                case NOT_DEFINED:
                    printf("Number not simple and not composite\n");
                    break;}
            break;}
        case FLAG_S: {
            char digits[10];
            int len = 0;
            status_t st1 = option_s(&n, digits, &len);
            if (st1 != OK)
                return 1;
            for (int j = len - 1; j >= 0; --j) {
                printf("%c", digits[j]);
                if (j > 0)
                    printf(" ");
            }
            printf("\n");
            break;}
        case FLAG_E: {
            long long table[10][10];
            int cols = 0;
            status_t st1 = option_e(&n, table, &cols);
            switch (st1) {
                case UNDEFINED:
                    printf("The number must be > 0 and < 11\n");
                    break;
                case OK:
                    for (int i = 0; i < 10; ++i) {
                        for (int j = 0; j < cols; ++j)
                            printf("%lld ", table[i][j]);
                        printf("\n");
                    }
                    break;}
            break;}
        case FLAG_A: {
            unsigned long long sum = 0;
            status_t st1 = option_a(&n, &sum);
            switch (st1) {
                case OVERFLOW:
                    printf("Overflow error\n");
                    return 1;
                case ZERO_ERROR:
                    printf("The number must be > 0\n");
                    return 1;
                case OK:
                    printf("%llu\n", sum);
                    break;
            }
            break;}
        case FLAG_F: {
            unsigned long long fact = 0;
            status_t st1 = option_f(&n, &fact);
            switch (st1) {
                case OVERFLOW:
                    printf("Overflow error\n");
                    return 1;
                case OK:
                    printf("%llu\n", fact);
                    break;
            }
            break;
        }
        default: return 1;
    }
    return 0;
}
