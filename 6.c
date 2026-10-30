#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <stdarg.h>

typedef enum {
    INVALID_INPUT = 0,
    OK = 1,
    INVALID_MEMORY = 2,
    OVERFLOW = 3
} status_t;

int my_strlen(const char *s) {
    if (s == NULL) return 0;
    int len = 0;
    while (s[len] != '\0') ++len;
    return len;
}

int my_isspace(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
}

int my_isdigit(char c) {
    return c >= '0' && c <= '9';
}

int my_isalpha(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

void skip_spaces(const char **p) {
    while (**p && my_isspace(**p))
        ++(*p);
}

int roman_digit(char c) {
    switch (c) {
        case 'I': return 1;
        case 'V': return 5;
        case 'X': return 10;
        case 'L': return 50;
        case 'C': return 100;
        case 'D': return 500;
        case 'M': return 1000;
        default:  return 0;
    }
}

int parse_roman(const char **p, int *out) {
    const char *s = *p;
    int result = 0;
    int prev = 0;
    int any = 0;
    while (*s && roman_digit(*s) > 0) {
        int v = roman_digit(*s);
        result += v;
        if (prev > 0 && prev < v)
            result -= 2 * prev;
        prev = v;
        ++s;
        any = 1;
    }
    if (!any) return 0;
    *p = s;
    *out = result;
    return 1;
}

unsigned fib_value(int idx) {
    if (idx == 1)
        return 1;
    if (idx == 2)
        return 2;
    unsigned a = 1, b = 2;
    for (int i = 3; i <= idx; ++i) {
        unsigned c = a + b;
        a = b;
        b = c;
    }
    return b;
}

int parse_zeckendorf(const char **p, unsigned *out) {
    const char *s = *p;
    int len = 0;
    while (s[len] == '0' || s[len] == '1')
        ++len;
    if (len < 2) return 0;
    if (s[len - 1] != '1')
        return 0;
    unsigned result = 0;
    int coeffs = len - 1;
    for (int i = 0; i < coeffs; ++i)
        if (s[i] == '1')
            result += fib_value(i + 1);
    *p = s + len;
    *out = result;
    return 1;
}

int valid_base(int base) {
    if (base < 2 || base > 36)
        return 10;
    return base;
}

int char_to_digit(char c) {
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'z')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'Z')
        return c - 'A' + 10;
    return -1;
}

int parse_int_base(const char **p, int base, long long *out) {
    const char *s = *p;
    int sign = 1;
    if (*s == '-') { sign = -1; ++s; }
    else if (*s == '+') ++s;
    long long result = 0;
    int any = 0;
    while (*s) {
        int digit = char_to_digit(*s);
        if (digit < 0 || digit >= base)
            break;
        if (result > (LLONG_MAX - digit) / base)
            return 0;
        result = result * base + digit;
        any = 1;
        ++s;
    }
    if (!any) return 0;
    *p = s;
    *out = result * sign;
    return 1;
}

int parse_uint_base(const char **p, int base, unsigned long long *out) {
    const char *s = *p;
    unsigned long long result = 0;
    int any = 0;
    while (*s) {
        int digit = char_to_digit(*s);
        if (digit < 0 || digit >= base)
            break;
        if (result > (ULLONG_MAX - digit) / base)
            return 0;
        result = result * base + digit;
        any = 1;
        ++s;
    }
    if (!any) return 0;
    *p = s;
    *out = result;
    return 1;
}

int parse_double(const char **p, double *out) {
    const char *s = *p;
    int sign = 1;
    if (*s == '-') { sign = -1; ++s; }
    else if (*s == '+') ++s;
    double result = 0.0;
    int any = 0;
    while (my_isdigit(*s)) {
        result = result * 10.0 + (*s - '0');
        ++s;
        any = 1;
    }
    if (*s == '.') {
        ++s;
        double frac = 0.1;
        while (my_isdigit(*s)) {
            result += (*s - '0') * frac;
            frac *= 0.1;
            ++s;
            any = 1;
        }
    }
    if (!any) return 0;
    if (*s == 'e' || *s == 'E') {
        ++s;
        int esign = 1;
        if (*s == '-') { esign = -1; ++s; }
        else if (*s == '+') ++s;
        int exp = 0;
        int eany = 0;
        while (my_isdigit(*s)) {
            exp = exp * 10 + (*s - '0');
            ++s;
            eany = 1;
        }
        if (eany) {
            double mult = 1.0;
            for (int i = 0; i < exp; ++i)
                mult *= 10.0;
            if (esign < 0) result /= mult;
            else result *= mult;
        }
    }
    *p = s;
    *out = result * sign;
    return 1;
}

int spec_len(const char *format) {
    const char *p = format + 1;
    while (*p) {
        if (my_isalpha(*p) || *p == '%')
            return (int)(p - format) + 1;
        ++p;
    }
    return 1;
}

int over_scan(const char **input, const char *format, va_list ap) {
    if (input == NULL || *input == NULL || format == NULL)
        return 0;
    const char *p = *input;
    int count = 0;
    while (*format) {
        if (my_isspace(*format)) {
            skip_spaces(&p);
            ++format;
            continue;
        }
        if (*format != '%') {
            if (*p != *format)
                break;
            ++p;
            ++format;
            continue;
        }
        char c1 = format[1];
        char c2 = format[2];
        if (c1 == 'R' && c2 == 'o') {
            skip_spaces(&p);
            int *out = va_arg(ap, int *);
            int val;
            if (!parse_roman(&p, &val)) break;
            *out = val;
            ++count;
            format += 3;
            continue;
        }
        if (c1 == 'Z' && c2 == 'r') {
            skip_spaces(&p);
            unsigned *out = va_arg(ap, unsigned *);
            unsigned val;
            if (!parse_zeckendorf(&p, &val)) break;
            *out = val;
            ++count;
            format += 3;
            continue;
        }
        if (c1 == 'C' && (c2 == 'v' || c2 == 'V')) {
            skip_spaces(&p);
            int *out = va_arg(ap, int *);
            int base = va_arg(ap, int);
            base = valid_base(base);
            long long val;
            if (!parse_int_base(&p, base, &val)) break;
            *out = (int)val;
            ++count;
            format += 3;
            continue;
        }
        int sl = spec_len(format);
        char type = format[sl - 1];
        if (type == 'd' || type == 'i') {
            skip_spaces(&p);
            int *out = va_arg(ap, int *);
            long long val;
            if (!parse_int_base(&p, 10, &val)) break;
            *out = (int)val;
            ++count;
        }
        else if (type == 'u') {
            skip_spaces(&p);
            unsigned *out = va_arg(ap, unsigned *);
            unsigned long long val;
            if (!parse_uint_base(&p, 10, &val)) break;
            *out = (unsigned)val;
            ++count;
        }
        else if (type == 'x' || type == 'X') {
            skip_spaces(&p);
            unsigned *out = va_arg(ap, unsigned *);
            unsigned long long val;
            if (!parse_uint_base(&p, 16, &val)) break;
            *out = (unsigned)val;
            ++count;
        }
        else if (type == 'o') {
            skip_spaces(&p);
            unsigned *out = va_arg(ap, unsigned *);
            unsigned long long val;
            if (!parse_uint_base(&p, 8, &val)) break;
            *out = (unsigned)val;
            ++count;
        }
        else if (type == 'f' || type == 'e' || type == 'g' ||
                 type == 'F' || type == 'E' || type == 'G') {
            skip_spaces(&p);
            if (format[1] == 'l') {
                double *out = va_arg(ap, double *);
                double val;
                if (!parse_double(&p, &val)) break;
                *out = val;
            } else {
                float *out = va_arg(ap, float *);
                double val;
                if (!parse_double(&p, &val)) break;
                *out = (float)val;
            }
            ++count;
        }
        else if (type == 's') {
            skip_spaces(&p);
            char *out = va_arg(ap, char *);
            int any = 0;
            while (*p && !my_isspace(*p)) {
                *out++ = *p++;
                any = 1;
            }
            *out = '\0';
            if (!any) break;
            ++count;
        }
        else if (type == 'c') {
            char *out = va_arg(ap, char *);
            if (!*p) break;
            *out = *p++;
            ++count;
        }
        format += sl;
    }
    *input = p;
    return count;
}

int oversscanf(const char *str, const char *format, ...) {
    if (str == NULL || format == NULL)
        return -1;
    const char *p = str;
    va_list ap;
    va_start(ap, format);
    int r = over_scan(&p, format, ap);
    va_end(ap);
    return r;
}

int overfscanf(FILE *stream, const char *format, ...) {
    if (stream == NULL || format == NULL)
        return -1;
    int cap = 256;
    int len = 0;
    char *buf = malloc(cap * sizeof(char));
    if (buf == NULL) return -1;
    int ch;
    while ((ch = fgetc(stream)) != EOF) {
        if (len + 1 >= cap) {
            int new_cap = cap * 2;
            char *tmp = realloc(buf, new_cap * sizeof(char));
            if (tmp == NULL) {
                free(buf);
                return -1;
            }
            buf = tmp;
            cap = new_cap;
        }
        buf[len++] = (char)ch;
    }
    buf[len] = '\0';
    const char *p = buf;
    va_list ap;
    va_start(ap, format);
    int r = over_scan(&p, format, ap);
    va_end(ap);
    free(buf);
    return r;
}

int main() {
    int num, x, a, b;
    unsigned z, u;
    float f;
    char s[100], c;
    printf("Ro\n");
    int r = oversscanf("MMXXIV", "%Ro", &num);
    printf("MMXXIV -> %d (r=%d)\n", num, r);
    r = oversscanf("XIV", "%Ro", &num);
    printf("XIV -> %d (r=%d)\n", num, r);
    r = oversscanf("MCMXC", "%Ro", &num);
    printf("MCMXC -> %d (r=%d)\n", num, r);
    printf("Zr\n");
    r = oversscanf("00101000011", "%Zr", &z);
    printf("00101000011 -> %u (r=%d)\n", z, r);
    printf("Cv\n");
    r = oversscanf("ff", "%Cv", &x, 16);
    printf("ff (16) -> %d (r=%d)\n", x, r);
    r = oversscanf("11111111", "%Cv", &x, 2);
    printf("11111111 (2) -> %d (r=%d)\n", x, r);
    printf("CV\n");
    r = oversscanf("FF", "%CV", &x, 16);
    printf("FF (16) -> %d (r=%d)\n", x, r);
    r = oversscanf("Z", "%CV", &x, 36);
    printf("Z (36) -> %d (r=%d)\n", x, r);
    printf("standard\n");
    r = oversscanf("42 hello 3.14", "%d %s %f", &a, s, &f);
    printf("42 hello 3.14 -> %d, %s, %.2f (r=%d)\n", a, s, f, r);
    r = oversscanf("-100 200", "%d %d", &a, &b);
    printf("-100 200 -> %d, %d (r=%d)\n", a, b, r);
    r = oversscanf("255", "%u", &u);
    printf("255 -> %u (r=%d)\n", u, r);
    r = oversscanf("X", "%c", &c);
    printf("X -> %c (r=%d)\n", c, r);
    printf("overfscanf\n");
    FILE *fp = fopen("test.txt", "w");
    if (fp) {
        fprintf(fp, "XIV 100"); fclose(fp);
    }
    fp = fopen("test.txt", "r");
    if (fp) {
        int v1, v2;
        r = overfscanf(fp, "%Ro %d", &v1, &v2);
        printf("XIV 100 -> %d, %d (r=%d)\n", v1, v2, r);
        fclose(fp);
    }
    return 0;
}