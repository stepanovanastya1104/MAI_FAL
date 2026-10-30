#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

typedef enum {
    INVALID_INPUT = 0,
    OK = 1,
    INVALID_MEMORY = 2,
    OVERFLOW = 3
} status_t;

int my_strlen(const char *s) {
    if (s == NULL)
        return 0;
    int len = 0;
    while (s[len] != '\0') ++len;
    return len;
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

char digit_to_char(int d) {
    if (d < 10)
        return (char)('0' + d);
    return (char)('a' + d - 10);
}


void trim_leading_zeros(char *s) {
    if (s == NULL) return;
    int i = 0;
    while (s[i] == '0' && s[i + 1] != '\0')
        ++i;
    if (i == 0)
        return;
    int j = 0;
    while (s[i] != '\0')
        s[j++] = s[i++];
    s[j] = '\0';
}

status_t add_in_base(const char *a, const char *b, int base, char **out) {
    if (a == NULL || b == NULL || out == NULL)
        return INVALID_INPUT;
    if (base < 2 || base > 36)
        return INVALID_INPUT;
    int la = my_strlen(a);
    int lb = my_strlen(b);
    int max_len = (la > lb ? la : lb) + 1;
    char *res = malloc((max_len + 1) * sizeof(char));
    if (res == NULL)
        return INVALID_MEMORY;
    int ia = la - 1;
    int ib = lb - 1;
    int pos = max_len;
    res[pos--] = '\0';
    int carry = 0;
    while (ia >= 0 || ib >= 0 || carry > 0) {
        int da = (ia >= 0) ? char_to_digit(a[ia]) : 0;
        int db = (ib >= 0) ? char_to_digit(b[ib]) : 0;
        if (da < 0 || da >= base || db < 0 || db >= base) {
            free(res);
            return INVALID_INPUT;
        }
        int sum = da + db + carry;
        carry = sum / base;
        int digit = sum % base;
        if (pos < 0) {
            free(res);
            return INVALID_MEMORY;
        }
        res[pos--] = digit_to_char(digit);
        --ia;
        --ib;
    }
    while (pos >= 0)
        res[pos--] = '0';
    trim_leading_zeros(res);
    *out = res;
    return OK;
}

status_t sum_all(int base, int count, ...) {
    if (base < 2 || base > 36)
        return INVALID_INPUT;
    if (count <= 0)
        return INVALID_INPUT;
    va_list ap;
    va_start(ap, count);
    char *acc = malloc(2 * sizeof(char));
    if (acc == NULL) {
        va_end(ap);
        return INVALID_MEMORY;
    }
    acc[0] = '0';
    acc[1] = '\0';
    for (int i = 0; i < count; ++i) {
        const char *num = va_arg(ap, const char *);
        if (num == NULL) {
            free(acc);
            va_end(ap);
            return INVALID_INPUT;
        }
        char *sum = NULL;
        status_t st = add_in_base(acc, num, base, &sum);
        if (st != OK) {
            free(acc);
            va_end(ap);
            return st;
        }
        free(acc);
        acc = sum;
    }
    va_end(ap);
    printf("Sum in base %d: %s\n", base, acc);
    free(acc);
    return OK;
}

int main() {
    printf("Test 1: base 10\n");
    sum_all(10, 3, "123", "456", "789");
    printf("\nTest 2: base 2\n");
    sum_all(2, 3, "101", "111", "1001");
    printf("\nTest 3: base 16\n");
    sum_all(16, 3, "ff", "1", "a");
    printf("\nTest 4: base 36\n");
    sum_all(36, 2, "z", "1");
    printf("\nTest 5: big numbers base 10\n");
    sum_all(10, 2,
            "999999999999999999999999999999",
            "1");
    printf("\nTest 6: leading zeros\n");
    sum_all(10, 2, "000123", "000456");
    return 0;
}