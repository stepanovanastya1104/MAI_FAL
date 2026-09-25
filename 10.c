#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

typedef enum {
    INVALID_INPUT = 0,
    OK = 1,
    INVALID_MEMORY = 2,
    ZERO_ERROR = 3,
    OVERFLOW = 4,
    STOP_INPUT = 5
} status_t;

int char_digit(char c) {
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'A' && c <= 'Z')
        return c - 'A' + 10;
    return -1;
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

void to_base(long long x, int base, char *out) {
    if (out == NULL || base < 2 || base > 36)
        return;
    if (x == 0) {
        out[0] = '0';
        out[1] = '\0';
        return;
    }
    char digits[64];
    int len = 0;
    while (x > 0) {
        int d = (int)(x % base);
        digits[len++] = (d < 10) ? ('0' + d) : ('A' + d - 10);
        x /= base;
    }
    int i = 0;
    for (int j = len - 1; j >= 0; --j)
        out[i++] = digits[j];
    out[i] = '\0';
}

status_t update(long long val, long long *max_abs, long long *max_val, long long *sum) {
    if (max_abs == NULL || max_val == NULL || sum == NULL)
        return INVALID_INPUT;
    long long a = (val < 0) ? -val : val;
    if (a > *max_abs) {
        *max_abs = a;
        *max_val = val;
    }
    if ((val > 0 && *sum > LLONG_MAX - val) || (val < 0 && *sum < LLONG_MIN - val))
        return OVERFLOW;
    *sum += val;
    return OK;
}

int main() {
    int base;
    printf("Enter base [2..36]: ");
    if (scanf("%d", &base) != 1) {
        printf("Invalid base\n");
        return 1;
    }
    if (base < 2 || base > 36) {
        printf("Base must be 2..36\n");
        return 1;
    }
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {}
    char buf[256];
    long long max_abs = -1;
    long long max_val = 0;
    long long sum = 0;
    int count = 0;
    printf("Enter numbers (or Stop):\n");
    while (1) {
        if (fgets(buf, sizeof(buf), stdin) == NULL)
            break;
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n')
            buf[len - 1] = '\0';
        if (strcmp(buf, "Stop") == 0)
            break;
        if (buf[0] == '\0')
            continue;
        long long val;
        status_t st = parse_in_base(buf, base, &val);
        if (st != OK) {
            printf("Invalid number: %s\n", buf);
            continue;
        }
        count++;
        status_t st2 = update(val, &max_abs, &max_val, &sum);
        if (st2 == OVERFLOW) {
            printf("Sum overflow\n");
            return 1;
        }
    }
    if (count == 0) {
        max_val = 0;
        sum = 0;
    }
    char s10[64], s9[64], s18[64], s27[64], s36[64];
    printf("Max:\n");
    printf("  base 10: %lld\n", max_val);
    to_base(max_val, 9, s9);   printf("  base  9: %s\n", s9);
    to_base(max_val, 18, s18); printf("  base 18: %s\n", s18);
    to_base(max_val, 27, s27); printf("  base 27: %s\n", s27);
    to_base(max_val, 36, s36); printf("  base 36: %s\n", s36);
    printf("Sum:\n");
    printf("  base 10: %lld\n", sum);
    to_base(sum, 9, s9);   printf("  base  9: %s\n", s9);
    to_base(sum, 18, s18); printf("  base 18: %s\n", s18);
    to_base(sum, 27, s27); printf("  base 27: %s\n", s27);
    to_base(sum, 36, s36); printf("  base 36: %s\n", s36);
    return 0;
}