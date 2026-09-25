#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

typedef enum {
    INVALID_INPUT = 0,
    OK = 1,
    INVALID_MEMORY = 2,
    ZERO_ERROR = 3,
    EPS_TOO_BIG = 4,
    EPS_TOO_SMALL = 5,
    UNDEFINED = 6,
    OVERFLOW = 7,
    FILE_ERROR = 8,
    INVALID_CHAR = 9
} status_t;

int char_digit(char c) {
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'z')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'Z')
        return c - 'A' + 10;
    return -1;
}

int read_lex(FILE *f, char *buf, int size) {
    if (f == NULL || buf == NULL || size < 2)
        return 0;
    int ch;
    int i = 0;
    while ((ch = fgetc(f)) != EOF) {
        if (ch != ' ' && ch != '\t' && ch != '\n')
            break;
    }
    if (ch == EOF)
        return 0;
    while (ch != EOF && ch != ' ' && ch != '\t' && ch != '\n') {
        if (i < size - 1)
            buf[i++] = (char)ch;
        ch = fgetc(f);
    }
    buf[i] = '\0';
    return 1;
}

status_t min_base(const char *s, int *base) {
    if (s == NULL || base == NULL || *s == '\0')
        return INVALID_INPUT;
    int max_digit = 0;
    for (const char *c = s; *c != '\0'; ++c) {
        int d = char_digit(*c);
        if (d < 0)
            return INVALID_CHAR;
        if (d > max_digit)
            max_digit = d;
    }
    *base = max_digit + 1;
    if (*base < 2)
        *base = 2;
    return OK;
}

status_t parse_in_base(const char *s, int base, long long *val) {
    if (s == NULL || val == NULL || *s == '\0')
        return INVALID_INPUT;
    if (base < 2 || base > 36)
        return INVALID_INPUT;
    long long result = 0;
    for (const char *c = s; *c != '\0'; ++c) {
        int d = char_digit(*c);
        if (d < 0 || d >= base)
            return INVALID_INPUT;
        if (result > (LLONG_MAX - d) / base)
            return OVERFLOW;
        result = result * base + d;
    }
    *val = result;
    return OK;
}

void zeros(const char *s, char *out) {
    if (s == NULL || out == NULL)
        return;
    const char *p = s;
    while (*p == '0')
        ++p;
    if (*p == '\0') {
        out[0] = '0';
        out[1] = '\0';
        return;
    }
    int i = 0;
    while (*p != '\0') {
        out[i++] = *p;
        ++p;
    }
    out[i] = '\0';
}

status_t process_file(FILE *in, FILE *out) {
    if (in == NULL || out == NULL)
        return INVALID_INPUT;
    char buf[256];
    char trimmed[256];
    int had_invalid = 0;
    while (read_lex(in, buf, sizeof(buf))) {
        int base;
        status_t st = min_base(buf, &base);
        if (st != OK) {
            had_invalid = 1;
            continue;
        }
        long long val;
        st = parse_in_base(buf, base, &val);
        if (st != OK) {
            had_invalid = 1;
            continue;
        }
        zeros(buf, trimmed);
        fprintf(out, "%s %d %lld\n", trimmed, base, val);
    }
    if (had_invalid)
        return INVALID_CHAR;
    return OK;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Invalid number of arguments\n");
        return 1;
    }
    const char *path_in = argv[1];
    const char *path_out = argv[2];
    FILE *in = fopen(path_in, "r");
    if (in == NULL) {
        printf("Cannot open %s\n", path_in);
        return 1;
    }
    FILE *out = fopen(path_out, "w");
    if (out == NULL) {
        printf("Cannot open %s\n", path_out);
        fclose(in);
        return 1;
    }
    status_t st = process_file(in, out);
    fclose(in);
    fclose(out);
    switch (st) {
        case OK:
            break;
        case INVALID_CHAR:
            printf("Warning: some tokens contained invalid characters\n");
            break;
        case INVALID_INPUT:
            printf("Invalid input data\n");
            return 1;
        default:
            printf("Unknown error\n");
            return 1;
    }
    return 0;
}