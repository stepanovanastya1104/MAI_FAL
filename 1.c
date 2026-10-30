#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

typedef enum {
    INVALID_INPUT = 0,
    OK = 1,
    INVALID_MEMORY = 2,
    OVERFLOW = 3
} status_t;

typedef enum {
    FLAG_L,
    FLAG_R,
    FLAG_U,
    FLAG_N,
    FLAG_C,
    FLAG_UNKNOWN
} flag_t;

int my_strlen(const char *s) {
    if (s == NULL)
        return 0;
    int len = 0;
    while (s[len] != '\0')
        ++len;
    return len;
}

int my_isdigit(char c) {
    return (c >= '0' && c <= '9');
}

int my_isalpha(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

char my_toupper(char c) {
    if (c >= 'a' && c <= 'z')
        return (char)(c - 'a' + 'A');
    return c;
}


status_t parse_flag(const char *s, flag_t *f) {
    if (s == NULL || f == NULL)
        return INVALID_INPUT;
    if (s[0] != '-' && s[0] != '/')
        return INVALID_INPUT;
    if (s[1] == '\0' || s[2] != '\0')
        return INVALID_INPUT;
    switch (s[1]) {
        case 'l': *f = FLAG_L; return OK;
        case 'r': *f = FLAG_R; return OK;
        case 'u': *f = FLAG_U; return OK;
        case 'n': *f = FLAG_N; return OK;
        case 'c': *f = FLAG_C; return OK;
        default:  return INVALID_INPUT;
    }
}

status_t validate_uint(const char *s, unsigned *n) {
    if (s == NULL || n == NULL || *s == '\0')
        return INVALID_INPUT;
    unsigned k = 0;
    for (const char *c = s; *c != '\0'; ++c) {
        if (*c < '0' || *c > '9')
            return INVALID_INPUT;
        unsigned d = (unsigned)(*c - '0');
        if (k > (UINT_MAX - d) / 10)
            return OVERFLOW;
        k = k * 10 + d;
    }
    *n = k;
    return OK;
}

status_t option_l(const char *s, int *len) {
    if (s == NULL || len == NULL)
        return INVALID_INPUT;
    *len = my_strlen(s);
    return OK;
}

status_t option_r(const char *s, char **out) {
    if (s == NULL || out == NULL)
        return INVALID_INPUT;
    int len = my_strlen(s);
    char *res = malloc((len + 1) * sizeof(char));
    if (res == NULL)
        return INVALID_MEMORY;
    for (int i = 0; i < len; ++i)
        res[i] = s[len - 1 - i];
    res[len] = '\0';
    *out = res;
    return OK;
}

status_t option_u(const char *s, char **out) {
    if (s == NULL || out == NULL)
        return INVALID_INPUT;
    int len = my_strlen(s);
    char *res = malloc((len + 1) * sizeof(char));
    if (res == NULL)
        return INVALID_MEMORY;
    for (int i = 0; i < len; ++i) {
        if (i % 2 == 1)
            res[i] = my_toupper(s[i]);
        else
            res[i] = s[i];
    }
    res[len] = '\0';
    *out = res;
    return OK;
}

status_t option_n(const char *s, char **out) {
    if (s == NULL || out == NULL)
        return INVALID_INPUT;
    const int len = my_strlen(s);
    char *res = malloc((len + 1) * sizeof(char));
    if (res == NULL)
        return INVALID_MEMORY;
    int pos = 0;
    for (int i = 0; i < len; ++i)
        if (my_isdigit(s[i]))
            res[pos++] = s[i];
    for (int i = 0; i < len; ++i)
        if (my_isalpha(s[i]))
            res[pos++] = s[i];
    for (int i = 0; i < len; ++i)
        if (!my_isdigit(s[i]) && !my_isalpha(s[i]))
            res[pos++] = s[i];
    res[pos] = '\0';
    *out = res;
    return OK;
}

status_t option_c(char **arr, int count, unsigned seed, char **out) {
    if (arr == NULL || out == NULL)
        return INVALID_INPUT;
    if (count < 0)
        return INVALID_INPUT;
    int total = 0;
    for (int i = 0; i < count; ++i)
        total += my_strlen(arr[i]);
    char *res = malloc((total + 1) * sizeof(char));
    if (res == NULL)
        return INVALID_MEMORY;
    res[0] = '\0';
    if (count == 0) {
        *out = res;
        return OK;
    }
    int *idx = malloc(count * sizeof(int));
    if (idx == NULL) {
        free(res);
        return INVALID_MEMORY;
    }
    for (int i = 0; i < count; ++i)
        idx[i] = i;
    srand(seed);
    for (int i = count - 1; i > 0; --i) {
        int j = rand() % (i + 1);
        int t = idx[i];
        idx[i] = idx[j];
        idx[j] = t;
    }
    int pos = 0;
    for (int k = 0; k < count; ++k) {
        const char *str = arr[idx[k]];
        int l = my_strlen(str);
        for (int i = 0; i < l; ++i)
            res[pos++] = str[i];
    }
    res[pos] = '\0';
    free(idx);
    *out = res;
    return OK;
}


int main(int argc, char *argv[]) {
    if (argc < 3) {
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
        case FLAG_L: {
            if (argc != 3) {
                printf("Invalid number of arguments for -l\n");
                return 1;
            }
            int len = 0;
            st = option_l(argv[2], &len);
            if (st != OK) {
                printf("option_l failed\n");
                return 1;
            }
            printf("Length: %d\n", len);
            break;
        }
        case FLAG_R: {
            if (argc != 3) {
                printf("Invalid number of arguments for -r\n");
                return 1;
            }
            char *out = NULL;
            st = option_r(argv[2], &out);
            if (st != OK) {
                printf("option_r failed\n");
                return 1;
            }
            printf("Result: %s\n", out);
            free(out);
            break;
        }
        case FLAG_U: {
            if (argc != 3) {
                printf("Invalid number of arguments for -u\n");
                return 1;
            }
            char *out = NULL;
            st = option_u(argv[2], &out);
            if (st != OK) {
                printf("option_u failed\n");
                return 1;
            }
            printf("Result: %s\n", out);
            free(out);
            break;
        }
        case FLAG_N: {
            if (argc != 3) {
                printf("Invalid number of arguments for -n\n");
                return 1;
            }
            char *out = NULL;
            st = option_n(argv[2], &out);
            if (st != OK) {
                printf("option_n failed\n");
                return 1;
            }
            printf("Result: %s\n", out);
            free(out);
            break;
        }
        case FLAG_C: {
            if (argc < 5) {
                printf("Invalid number of arguments for -c\n");
                return 1;
            }
            unsigned seed;
            st = validate_uint(argv[3], &seed);
            if (st != OK) {
                printf("Invalid seed\n");
                return 1;
            }
            int count = argc - 4;
            char *out = NULL;
            st = option_c(argv + 4, count, seed, &out);
            if (st != OK) {
                printf("option_c failed\n");
                return 1;
            }
            printf("Result: %s\n", out);
            free(out);
            break;
        }
        default:
            return 1;
    }
    return 0;
}