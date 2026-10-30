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

typedef struct {
    char *buf;
    int size;
    int len;
} OutBuf;

int my_strlen(const char *s) {
    if (s == NULL)
        return 0;
    int len = 0;
    while (s[len] != '\0')
        ++len;
    return len;
}

void buf_putc(OutBuf *b, char c) {
    if (b->len + 1 < b->size)
        b->buf[b->len] = c;
    b->len++;
}

void buf_puts(OutBuf *b, const char *s) {
    if (s == NULL) return;
    while (*s) {
        buf_putc(b, *s);
        ++s;
    }
}

void buf_put_uint(OutBuf *b, unsigned long long x, int base, int upper) {
    const char *digits = upper
        ? "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        : "0123456789abcdefghijklmnopqrstuvwxyz";
    char tmp[80];
    int n = 0;
    if (x == 0) {
        buf_putc(b, '0');
        return;
    }
    while (x > 0) {
        tmp[n++] = digits[x % (unsigned)base];
        x /= (unsigned)base;
    }
    for (int i = n - 1; i >= 0; --i)
        buf_putc(b, tmp[i]);
}

void buf_put_int(OutBuf *b, long long x, int base, int upper) {
    if (x < 0) {
        buf_putc(b, '-');
        unsigned long long ux = (unsigned long long)(-(x + 1)) + 1ULL;
        buf_put_uint(b, ux, base, upper);
    } else {
        buf_put_uint(b, (unsigned long long)x, base, upper);
    }
}

void buf_put_roman(OutBuf *b, int x) {
    if (x <= 0 || x > 3999) {
        buf_putc(b, '?');
        return;
    }
    const int values[] = {1000, 900, 500, 400, 100, 90, 50, 40, 10, 9, 5, 4, 1};
    const char *symbols[] = {"M", "CM", "D", "CD", "C", "XC", "L", "XL", "X", "IX", "V", "IV", "I"};
    for (int i = 0; i < 13; ++i) {
        while (x >= values[i]) {
            buf_puts(b, symbols[i]);
            x -= values[i];
        }
    }
}

void buf_put_zeckendorf(OutBuf *b, unsigned x) {
    unsigned fib[64];
    int n = 2;
    fib[0] = 1;
    fib[1] = 2;
    while (n < 63 && fib[n - 1] + fib[n - 2] <= x + 1) {
        fib[n] = fib[n - 1] + fib[n - 2];
        ++n;
    }
    char digits[64];
    int len = 0;
    unsigned rem = x;
    int found = 0;
    for (int i = n - 1; i >= 0; --i) {
        if (fib[i] <= rem) {
            rem -= fib[i];
            digits[len++] = '1';
            found = 1;
        } else if (found) {
            digits[len++] = '0';
        }
    }
    for (int i = len - 1; i >= 0; --i)
        buf_putc(b, digits[i]);
    buf_putc(b, '1');
}

void buf_put_dump(OutBuf *b, const void *data, int size) {
    const unsigned char *bytes = data;
    for (int i = 0; i < size; ++i) {
        if (i > 0)
            buf_putc(b, ' ');
        unsigned val = bytes[i];
        if (val == 0) {
            buf_putc(b, '0');
            continue;
        }
        char tmp[9];
        int n = 0;
        while (val > 0) {
            tmp[n++] = (char)('0' + (val & 1u));
            val >>= 1;
        }
        for (int j = n - 1; j >= 0; --j)
            buf_putc(b, tmp[j]);
    }
}

int valid_base(int base) {
    if (base < 2 || base > 36)
        return 10;
    return base;
}

int parse_in_base(const char *s, int base, unsigned long long *out) {
    if (s == NULL || out == NULL)
        return 0;
    const char *p = s;
    while (*p == ' ' || *p == '\t')
        ++p;
    int sign = 1;
    if (*p == '-') {
        sign = -1; ++p;
    }
    else if (*p == '+') {
        ++p;
    }
    unsigned long long result = 0;
    int any = 0;
    while (*p) {
        int digit;
        if (*p >= '0' && *p <= '9')
            digit = *p - '0';
        else if (*p >= 'a' && *p <= 'z')
            digit = *p - 'a' + 10;
        else if (*p >= 'A' && *p <= 'Z')
            digit = *p - 'A' + 10;
        else
            return 0;
        if (digit >= base)
            return 0;
        if (result > (ULLONG_MAX - (unsigned long long)digit) / (unsigned)base)
            return 0;
        result = result * (unsigned)base + (unsigned long long)digit;
        any = 1;
        ++p;
    }
    if (!any)
        return 0;
    if (sign < 0)
        *out = (unsigned long long)(-(long long)result);
    else
        *out = result;
    return 1;
}

void buf_put_ull(OutBuf *b, unsigned long long x, int min_width, char pad, int upper) {
    char tmp[64];
    int n = 0;
    const char *digits = upper
    ? "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    : "0123456789abcdefghijklmnopqrstuvwxyz";
    if (x == 0) {
        tmp[n++] = '0';
    } else {
        while (x > 0) {
            tmp[n++] = digits[x % 10];
            x /= 10;
        }
    }
    while (n < min_width) {
        tmp[n++] = pad;
    }
    for (int i = n - 1; i >= 0; --i)
        buf_putc(b, tmp[i]);
}

void buf_put_ll_signed(OutBuf *b, long long x, int min_width, char pad) {
    if (x < 0) {
        buf_putc(b, '-');
        unsigned long long ux = (unsigned long long)(-(x + 1)) + 1ULL;
        buf_put_ull(b, ux, min_width > 0 ? min_width : 0, pad, 0);
        return;
    }
    buf_put_ull(b, (unsigned long long)x, min_width, pad, 0);
}

int parse_spec(const char *p, char *out, int *len, int *width, char *pad) {
    const char *q = p + 1;
    *pad = ' ';
    int left = 0;
    if (*q == '-') {
        left = 1; *pad = ' '; ++q;
    }
    else if (*q == '0') {
        *pad = '0'; ++q;
    }
    int w = 0;
    while (*q >= '0' && *q <= '9') {
        w = w * 10 + (*q - '0');
        ++q;
    }
    if (*q == '.') {
        ++q;
        while (*q >= '0' && *q <= '9')
            ++q;
    }
    if (*q == 'l') {
        ++q;
        if (*q == 'l') ++q;
    } else if (*q == 'h') {
        ++q;
        if (*q == 'h') ++q;
    } else if (*q == 'z' || *q == 'j' || *q == 't' || *q == 'L') {
        ++q;
    }
    if (*q == '\0')
        return 0;
    *width = w;
    *len = (int)(q - p) + 1;
    for (int i = 0; i < *len; ++i)
        out[i] = p[i];
    out[*len] = '\0';
    if (left) out[0] = '-';
    return 1;
}

void buf_put_width_padded(OutBuf *b, const char *s, int len, int width, char pad) {
    int need = width - len;
    if (need > 0) {
        for (int i = 0; i < need; ++i)
            buf_putc(b, pad);
    }
    for (int i = 0; i < len; ++i)
        buf_putc(b, s[i]);
}

void buf_put_float(OutBuf *b, double v, int width, char pad, int upper) {
    char tmp[64];
    int n = 0;
    if (v < 0) {
        buf_putc(b, '-');
        v = -v;
    }
    double ipart_d;
    double fpart = 0.0;
    unsigned long long ipart = (unsigned long long)v;
    ipart_d = (double)ipart;
    fpart = v - ipart_d;
    char ibuf[32];
    int ilen = 0;
    if (ipart == 0) {
        ibuf[ilen++] = '0';
    } else {
        while (ipart > 0) {
            ibuf[ilen++] = (char)('0' + (ipart % 10));
            ipart /= 10;
        }
    }
    for (int i = ilen - 1; i >= 0; --i)
        tmp[n++] = ibuf[i];
    tmp[n++] = '.';
    for (int i = 0; i < 6; ++i) {
        fpart *= 10.0;
        int d = (int)fpart;
        if (d > 9)
            d = 9;
        tmp[n++] = (char)('0' + d);
        fpart -= d;
    }
    tmp[n] = '\0';
    (void)upper;
    buf_put_width_padded(b, tmp, n, width, pad);
}

int over_format(OutBuf *b, const char *format, va_list ap) {
    if (b == NULL || format == NULL)
        return -1;
    const char *p = format;
    while (*p) {
        if (*p != '%') {
            buf_putc(b, *p);
            ++p;
            continue;
        }
        char c1 = p[1];
        char c2 = p[2];
        if (c1 == 'R' && c2 == 'o') {
            int v = va_arg(ap, int);
            buf_put_roman(b, v);
            p += 3;
            continue;
        }
        if (c1 == 'Z' && c2 == 'r') {
            unsigned v = va_arg(ap, unsigned);
            buf_put_zeckendorf(b, v);
            p += 3;
            continue;
        }
        if (c1 == 'C' && c2 == 'v') {
            int v = va_arg(ap, int);
            int base = va_arg(ap, int);
            base = valid_base(base);
            buf_put_int(b, v, base, 0);
            p += 3;
            continue;
        }
        if (c1 == 'C' && c2 == 'V') {
            int v = va_arg(ap, int);
            int base = va_arg(ap, int);
            base = valid_base(base);
            buf_put_int(b, v, base, 1);
            p += 3;
            continue;
        }
        if (c1 == 't' && c2 == 'o') {
            const char *s = va_arg(ap, const char *);
            int base = va_arg(ap, int);
            base = valid_base(base);
            unsigned long long val = 0;
            if (parse_in_base(s, base, &val))
                buf_put_uint(b, val, 10, 0);
            else
                buf_putc(b, '?');
            p += 3;
            continue;
        }
        if (c1 == 'T' && c2 == 'O') {
            const char *s = va_arg(ap, const char *);
            int base = va_arg(ap, int);
            base = valid_base(base);
            unsigned long long val = 0;
            if (parse_in_base(s, base, &val))
                buf_put_uint(b, val, 10, 1);
            else
                buf_putc(b, '?');
            p += 3;
            continue;
        }
        if (c1 == 'm' && c2 == 'i') {
            int v = va_arg(ap, int);
            buf_put_dump(b, &v, sizeof(int));
            p += 3;
            continue;
        }
        if (c1 == 'm' && c2 == 'u') {
            unsigned v = va_arg(ap, unsigned);
            buf_put_dump(b, &v, sizeof(unsigned));
            p += 3;
            continue;
        }
        if (c1 == 'm' && c2 == 'd') {
            double v = va_arg(ap, double);
            buf_put_dump(b, &v, sizeof(double));
            p += 3;
            continue;
        }
        if (c1 == 'm' && c2 == 'f') {
            double v = va_arg(ap, double);
            float fv = (float)v;
            buf_put_dump(b, &fv, sizeof(float));
            p += 3;
            continue;
        }
        char spec[32];
        int len = 0;
        int width = 0;
        char pad = ' ';
        if (!parse_spec(p, spec, &len, &width, &pad)) {
            buf_putc(b, '%');
            ++p;
            continue;
        }
        char ch = spec[len - 1];
        if (ch == 'd' || ch == 'i') {
            long long v;
            if (spec[len - 2] == 'l' && len >= 3 && spec[len - 3] == 'l')
                v = va_arg(ap, long long);
            else if (spec[len - 2] == 'l')
                v = (long long)va_arg(ap, long);
            else
                v = (long long)va_arg(ap, int);
            buf_put_ll_signed(b, v, width, pad);
        }
        else if (ch == 'u') {
            unsigned long long v;
            if (spec[len - 2] == 'l' && len >= 3 && spec[len - 3] == 'l')
                v = va_arg(ap, unsigned long long);
            else if (spec[len - 2] == 'l')
                v = (unsigned long long)va_arg(ap, unsigned long);
            else
                v = (unsigned long long)va_arg(ap, unsigned);
            buf_put_ull(b, v, width, pad, 0);
        }
        else if (ch == 'x' || ch == 'X') {
            unsigned long long v;
            if (spec[len - 2] == 'l' && len >= 3 && spec[len - 3] == 'l')
                v = va_arg(ap, unsigned long long);
            else if (spec[len - 2] == 'l')
                v = (unsigned long long)va_arg(ap, unsigned long);
            else
                v = (unsigned long long)va_arg(ap, unsigned);
            buf_put_uint(b, v, 16, ch == 'X');
        }
        else if (ch == 'o') {
            unsigned long long v = va_arg(ap, unsigned);
            buf_put_uint(b, v, 8, 0);
        }
        else if (ch == 'b') {
            unsigned long long v = va_arg(ap, unsigned);
            buf_put_uint(b, v, 2, 0);
        }
        else if (ch == 'c') {
            int v = va_arg(ap, int);
            char c = (char)v;
            buf_put_width_padded(b, &c, 1, width, pad);
        }
        else if (ch == 's') {
            char *s = va_arg(ap, char *);
            if (s == NULL) s = "(null)";
            int sl = my_strlen(s);
            buf_put_width_padded(b, s, sl, width, pad);
        }
        else if (ch == 'f' || ch == 'F') {
            double v = va_arg(ap, double);
            buf_put_float(b, v, width, pad, ch == 'F');
        }
        else if (ch == 'e' || ch == 'E' || ch == 'g' || ch == 'G') {
            double v = va_arg(ap, double);
            buf_put_float(b, v, width, pad, ch == 'E' || ch == 'G');
        }
        else if (ch == '%') {
            buf_putc(b, '%');
        }
        else {
            buf_putc(b, '%');
            buf_putc(b, ch);
        }
        p += len;
    }
    return b->len;
}

int oversprintf(char *str, const char *format, ...) {
    if (str == NULL || format == NULL)
        return -1;
    OutBuf b;
    b.buf = str;
    b.size = INT_MAX;
    b.len = 0;
    va_list ap;
    va_start(ap, format);
    int r = over_format(&b, format, ap);
    va_end(ap);
    str[b.len] = '\0';
    return r;
}

int overfprintf(FILE *stream, const char *format, ...) {
    if (stream == NULL || format == NULL)
        return -1;
    int cap = 256;
    char *buf = malloc((size_t)cap * sizeof(char));
    if (buf == NULL)
        return -1;
    OutBuf b;
    b.buf = buf;
    b.size = cap;
    b.len = 0;
    va_list ap;
    va_start(ap, format);
    int r = over_format(&b, format, ap);
    va_end(ap);
    while (b.len >= cap) {
        cap = b.len + 1;
        char *tmp = realloc(buf, (size_t)cap * sizeof(char));
        if (tmp == NULL) {
            free(buf);
            return -1;
        }
        buf = tmp;
        b.buf = buf;
        b.size = cap;
        b.len = 0;
        va_start(ap, format);
        r = over_format(&b, format, ap);
        va_end(ap);
    }
    buf[b.len] = '\0';
    for (int i = 0; i < b.len; ++i)
        fputc(buf[i], stream);
    free(buf);
    return r;
}

int main() {
    char buf[2048];
    oversprintf(buf, "Roman 2024: %Ro\n", 2024);
    overfprintf(stdout, "%s", buf);
    oversprintf(buf, "Zeckendorf 100: %Zr\n", 100u);
    overfprintf(stdout, "%s", buf);
    oversprintf(buf, "Base16 255 lower: %Cv\n", 255, 16);
    overfprintf(stdout, "%s", buf);
    oversprintf(buf, "Base16 255 upper: %CV\n", 255, 16);
    overfprintf(stdout, "%s", buf);
    oversprintf(buf, "Base10 from FF(16): %to\n", "FF", 16);
    overfprintf(stdout, "%s", buf);
    oversprintf(buf, "Base10 from ff(16): %TO\n", "ff", 16);
    overfprintf(stdout, "%s", buf);
    int x = -123456;
    oversprintf(buf, "Dump int: %mi\n", x);
    overfprintf(stdout, "%s", buf);
    unsigned u = 4000000000u;
    oversprintf(buf, "Dump unsigned: %mu\n", u);
    overfprintf(stdout, "%s", buf);
    double d = 3.14;
    oversprintf(buf, "Dump double: %md\n", d);
    overfprintf(stdout, "%s", buf);
    float f = 1.5f;
    oversprintf(buf, "Dump float: %mf\n", f);
    overfprintf(stdout, "%s", buf);
    overfprintf(stdout, "Standard: %d %s %c %f %x %u\n", 42, "hello", 'A', 3.14, 255u, 100u);
    overfprintf(stdout, "Width: [%5d] [%-5d] [%05d]\n", 42, 42, 42);
    oversprintf(buf, "id=%d, name=%s, roman=%Ro, hex=%Cv", 42, "Alice", 2024, 255, 16);
    overfprintf(stdout, "%s", buf);
    return 0;
}