#include <stdio.h>
#include <limits.h>

enum status {
    OK,
    ERR_NULL,
    ERR_BAD_R,
    ERR_SMALL_BUF,
    ERR_BAD_NUMBER,
    ERR_OVERFLOW,
    ERR_ARGS
};

#define BUF 70

unsigned long long add(unsigned long long a, unsigned long long b) {
    unsigned long long c;
    while (b != 0) {
        c = (a & b) << 1;
        a = a ^ b;
        b = c;
    }
    return a;
}

enum status read_number(const char *s, unsigned long long *num, int *minus) {
    unsigned long long res = 0;
    unsigned long long limit;
    int i = 0;
    int was_digit = 0;
    int neg = 0;
    if (s == NULL || num == NULL || minus == NULL) {
        return ERR_NULL;
    }
    if (s[0] == '-') {
        neg = 1;
        i++;
    } else if (s[0] == '+') {
        i++;
    }
    limit = LLONG_MAX;
    if (neg == 1) {
        limit = limit + 1;
    }
    while (s[i] != '\0') {
        if (s[i] < '0' || s[i] > '9') {
            return ERR_BAD_NUMBER;
        }
        if (res > (limit - (s[i] - '0')) / 10) {
             return ERR_OVERFLOW;
        }
        res = res * 10 + (s[i] - '0');
        was_digit = 1;
        i++;
    }
    if (was_digit == 0) {
        return ERR_BAD_NUMBER;
    }
    *num = res;
    *minus = neg;
    return OK;
}

enum status to_base(unsigned long long num, int minus, int r, char *out, int out_size) {
    const char *digits = "0123456789ABCDEFGHIJKLMNOPQRSTUV";
    char tmp[BUF];
    int mask;
    int n = 0;
    int j;
    int pos = 0;
    int need;
    if (out == NULL) {
        return ERR_NULL;
    }
    if (r < 1 || r > 5) {
        return ERR_BAD_R;
    }
    mask = ~(~0 << r);
    if (num == 0) {
        tmp[n] = '0';
        n = add(n, 1);
    }
    while (num != 0) {
        tmp[n] = digits[num & mask];
        n = add(n, 1);
        num = num >> r;
    }
    need = add(n, 1);
    if (minus == 1) {
        need = add(need, 1);
    }
    if (need > out_size) {
        return ERR_SMALL_BUF;
    }
    if (minus == 1) {
        out[pos] = '-';
        pos = add(pos, 1);
    }
    j = n;
    while (j > 0) {
        j = add(j, -1);
        out[pos] = tmp[j];
        pos = add(pos, 1);
    }
    out[pos] = '\0';
    return OK;
}

const char *error_text(enum status st) {
    switch (st) {
    case OK: return "all ok";
    case ERR_NULL: return "null pointer";
    case ERR_BAD_R: return "r must be from 1 to 5";
    case ERR_SMALL_BUF: return "buffer is too small";
    case ERR_BAD_NUMBER: return "this is not a decimal number";
    case ERR_OVERFLOW: return "number is too big";
    case ERR_ARGS: return "wrong arguments";
    default: return "unknown error";
    }
}

int main(int argc, char *argv[]) {
    int r;
    unsigned long long num;
    int minus;
    char res[BUF];
    enum status st;
    if (argc < 2) {
        printf("Error: %s\n", error_text(ERR_ARGS));
        printf("Usage: %s number1 number2 ...\n", argv[0]);
        return 1;
    }
    for (int k = 1; k < argc; k++) {
        num = 0;
        minus = 0;
        st = read_number(argv[k], &num, &minus);
        if (st != OK) {
            printf("%s: error: %s\n", argv[k], error_text(st));
            continue;
        }
        printf("Number: %s\n", argv[k]);
        for (r = 1; r <= 5; r++) {
            st = to_base(num, minus, r, res, BUF);
            if (st == OK) {
                printf("  base %d (r=%d): %s\n", 1 << r, r, res);
            } else {
                printf("  r=%d: error: %s\n", r, error_text(st));
            }
        }
    }
    return 0;
}