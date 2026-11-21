#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#define INSTR_LEN 1024
#define NAME_LEN 8
#define MAX_PARAMS 2
#define MAX_DEG 1000000

enum status {
    OK,
    ERR_ARGS,
    ERR_OPEN,
    ERR_READ,
    ERR_SYNTAX,
    ERR_COMMENT,
    ERR_UNKNOWN,
    ERR_PARAMS,
    ERR_DIV_ZERO,
    ERR_NOT_DIVISIBLE,
    ERR_OVERFLOW,
    ERR_MEMORY
};

enum op { OP_ADD, OP_SUB, OP_MULT, OP_DIV, OP_MOD, OP_EVAL, OP_DIFF, OP_CMPS };

typedef struct Term {
    long long coef;
    int deg;
    struct Term *next;
} Term;

typedef struct {
    char name[NAME_LEN];
    char params[MAX_PARAMS][INSTR_LEN];
    int count;
} Call;

const char *error_text(enum status st)
{
    switch (st) {
    case OK:
        return "all ok";
    case ERR_ARGS:
        return "wrong arguments";
    case ERR_OPEN:
        return "can not open file";
    case ERR_READ:
        return "can not read file";
    case ERR_SYNTAX:
        return "wrong syntax";
    case ERR_COMMENT:
        return "bad comment (not closed or nested)";
    case ERR_UNKNOWN:
        return "unknown instruction";
    case ERR_PARAMS:
        return "wrong number of parameters";
    case ERR_DIV_ZERO:
        return "division by zero polynomial";
    case ERR_NOT_DIVISIBLE:
        return "coefficients are not divisible in integers";
    case ERR_OVERFLOW:
        return "number is too big";
    case ERR_MEMORY:
        return "no memory";
    default:
        return "unknown error";
    }
}

enum status add_ll(long long a, long long b, long long *out)
{
    long long r;

    if ((b > 0 && a > LLONG_MAX - b) || (b < 0 && a < LLONG_MIN - b)) {
        return ERR_OVERFLOW;
    }
    r = a + b;
    if (r == LLONG_MIN) {
        return ERR_OVERFLOW;
    }
    *out = r;
    return OK;
}

enum status mul_ll(long long a, long long b, long long *out)
{
    long long r;

    if (a == 0 || b == 0) {
        *out = 0;
        return OK;
    }
    if (a > 0) {
        if (b > 0) {
            if (a > LLONG_MAX / b) {
                return ERR_OVERFLOW;
            }
        } else if (b < LLONG_MIN / a) {
            return ERR_OVERFLOW;
        }
    } else {
        if (b > 0) {
            if (a < LLONG_MIN / b) {
                return ERR_OVERFLOW;
            }
        } else if (b < LLONG_MAX / a) {
            return ERR_OVERFLOW;
        }
    }
    r = a * b;
    if (r == LLONG_MIN) {
        return ERR_OVERFLOW;
    }
    *out = r;
    return OK;
}

enum status pow_ll(long long x, int n, long long *out)
{
    long long r = 1;
    int i;
    enum status st;

    for (i = 0; i < n; i++) {
        st = mul_ll(r, x, &r);
        if (st != OK) {
            return st;
        }
    }
    *out = r;
    return OK;
}

void poly_free(Term *p)
{
    Term *t;

    while (p != NULL) {
        t = p;
        p = p->next;
        free(t);
    }
}

enum status poly_copy(const Term *src, Term **out)
{
    Term *head = NULL;
    Term **tail = &head;
    Term *n;

    for (; src != NULL; src = src->next) {
        n = (Term *)malloc(sizeof(Term));
        if (n == NULL) {
            poly_free(head);
            return ERR_MEMORY;
        }
        *n = *src;
        n->next = NULL;
        *tail = n;
        tail = &n->next;
    }
    *out = head;
    return OK;
}

enum status poly_add_term(Term **head, long long coef, int deg)
{
    Term **pp = head;
    Term *n;
    long long sum;
    enum status st;

    if (coef == 0) {
        return OK;
    }
    if (coef == LLONG_MIN || deg < 0 || deg > MAX_DEG) {
        return ERR_OVERFLOW;
    }
    while (*pp != NULL && (*pp)->deg > deg) {
        pp = &(*pp)->next;
    }
    if (*pp != NULL && (*pp)->deg == deg) {
        st = add_ll((*pp)->coef, coef, &sum);
        if (st != OK) {
            return st;
        }
        if (sum == 0) {
            n = *pp;
            *pp = n->next;
            free(n);
        } else {
            (*pp)->coef = sum;
        }
        return OK;
    }
    n = (Term *)malloc(sizeof(Term));
    if (n == NULL) {
        return ERR_MEMORY;
    }
    n->coef = coef;
    n->deg = deg;
    n->next = *pp;
    *pp = n;
    return OK;
}

enum status poly_const(long long c, Term **out)
{
    Term *res = NULL;
    enum status st = poly_add_term(&res, c, 0);

    if (st != OK) {
        return st;
    }
    *out = res;
    return OK;
}

enum status poly_add(const Term *a, const Term *b, Term **out)
{
    Term *res = NULL;
    enum status st = poly_copy(a, &res);

    for (; st == OK && b != NULL; b = b->next) {
        st = poly_add_term(&res, b->coef, b->deg);
    }
    if (st != OK) {
        poly_free(res);
        return st;
    }
    *out = res;
    return OK;
}

enum status poly_sub(const Term *a, const Term *b, Term **out)
{
    Term *res = NULL;
    enum status st = poly_copy(a, &res);

    for (; st == OK && b != NULL; b = b->next) {
        st = poly_add_term(&res, -b->coef, b->deg);
    }
    if (st != OK) {
        poly_free(res);
        return st;
    }
    *out = res;
    return OK;
}

enum status poly_mul(const Term *a, const Term *b, Term **out)
{
    Term *res = NULL;
    const Term *x;
    const Term *y;
    long long c;
    enum status st = OK;

    for (x = a; st == OK && x != NULL; x = x->next) {
        for (y = b; st == OK && y != NULL; y = y->next) {
            st = mul_ll(x->coef, y->coef, &c);
            if (st == OK) {
                st = poly_add_term(&res, c, x->deg + y->deg);
            }
        }
    }
    if (st != OK) {
        poly_free(res);
        return st;
    }
    *out = res;
    return OK;
}

enum status poly_divmod(const Term *a, const Term *b, Term **q, Term **r)
{
    Term *quo = NULL;
    Term *rem = NULL;
    const Term *t;
    long long c;
    long long m;
    int d;
    enum status st;

    if (b == NULL) {
        return ERR_DIV_ZERO;
    }
    st = poly_copy(a, &rem);
    while (st == OK && rem != NULL && rem->deg >= b->deg) {
        if (rem->coef % b->coef != 0) {
            st = ERR_NOT_DIVISIBLE;
            break;
        }
        c = rem->coef / b->coef;
        d = rem->deg - b->deg;
        st = poly_add_term(&quo, c, d);
        for (t = b; st == OK && t != NULL; t = t->next) {
            st = mul_ll(c, t->coef, &m);
            if (st == OK) {
                st = poly_add_term(&rem, -m, d + t->deg);
            }
        }
    }
    if (st != OK) {
        poly_free(quo);
        poly_free(rem);
        return st;
    }
    *q = quo;
    *r = rem;
    return OK;
}

enum status poly_diff(const Term *p, Term **out)
{
    Term *res = NULL;
    long long c;
    enum status st = OK;

    for (; st == OK && p != NULL; p = p->next) {
        if (p->deg > 0) {
            st = mul_ll(p->coef, p->deg, &c);
            if (st == OK) {
                st = poly_add_term(&res, c, p->deg - 1);
            }
        }
    }
    if (st != OK) {
        poly_free(res);
        return st;
    }
    *out = res;
    return OK;
}

enum status poly_eval(const Term *p, long long x, long long *out)
{
    const Term *t;
    long long r;
    long long pw;
    int cur;
    enum status st;

    if (p == NULL) {
        *out = 0;
        return OK;
    }
    r = p->coef;
    cur = p->deg;
    for (t = p->next; t != NULL; t = t->next) {
        st = pow_ll(x, cur - t->deg, &pw);
        if (st == OK) {
            st = mul_ll(r, pw, &r);
        }
        if (st == OK) {
            st = add_ll(r, t->coef, &r);
        }
        if (st != OK) {
            return st;
        }
        cur = t->deg;
    }
    st = pow_ll(x, cur, &pw);
    if (st == OK) {
        st = mul_ll(r, pw, &r);
    }
    if (st != OK) {
        return st;
    }
    *out = r;
    return OK;
}

enum status poly_pow(const Term *q, int n, Term **out)
{
    Term *res = NULL;
    Term *tmp = NULL;
    int i;
    enum status st = poly_const(1, &res);

    for (i = 0; st == OK && i < n; i++) {
        st = poly_mul(res, q, &tmp);
        if (st == OK) {
            poly_free(res);
            res = tmp;
        }
    }
    if (st != OK) {
        poly_free(res);
        return st;
    }
    *out = res;
    return OK;
}

enum status poly_mul_pow(Term **res, const Term *q, int n)
{
    Term *pw = NULL;
    Term *tmp = NULL;
    enum status st = poly_pow(q, n, &pw);

    if (st != OK) {
        return st;
    }
    st = poly_mul(*res, pw, &tmp);
    poly_free(pw);
    if (st != OK) {
        return st;
    }
    poly_free(*res);
    *res = tmp;
    return OK;
}

enum status poly_compose(const Term *p, const Term *q, Term **out)
{
    Term *res = NULL;
    const Term *t;
    int cur;
    enum status st;

    if (p == NULL) {
        *out = NULL;
        return OK;
    }
    st = poly_const(p->coef, &res);
    cur = p->deg;
    for (t = p->next; st == OK && t != NULL; t = t->next) {
        st = poly_mul_pow(&res, q, cur - t->deg);
        if (st == OK) {
            st = poly_add_term(&res, t->coef, 0);
        }
        cur = t->deg;
    }
    if (st == OK) {
        st = poly_mul_pow(&res, q, cur);
    }
    if (st != OK) {
        poly_free(res);
        return st;
    }
    *out = res;
    return OK;
}

enum status parse_poly(const char *s, Term **out)
{
    Term *p = NULL;
    long long coef;
    int pos = 0;
    int sign;
    int has;
    int deg;
    int d;
    enum status st = OK;

    if (s[0] == '\0') {
        return ERR_SYNTAX;
    }
    while (s[pos] != '\0') {
        sign = 1;
        if (s[pos] == '+') {
            pos++;
        } else if (s[pos] == '-') {
            sign = -1;
            pos++;
        } else if (pos != 0) {
            st = ERR_SYNTAX;
            break;
        }
        coef = 0;
        has = 0;
        while (s[pos] >= '0' && s[pos] <= '9') {
            d = s[pos] - '0';
            if (coef > (LLONG_MAX - d) / 10) {
                st = ERR_OVERFLOW;
                break;
            }
            coef = coef * 10 + d;
            has = 1;
            pos++;
        }
        if (st != OK) {
            break;
        }
        deg = 0;
        if (s[pos] == 'x') {
            pos++;
            if (!has) {
                coef = 1;
            }
            deg = 1;
            if (s[pos] == '^') {
                pos++;
                deg = 0;
                has = 0;
                while (s[pos] >= '0' && s[pos] <= '9') {
                    deg = deg * 10 + (s[pos] - '0');
                    if (deg > MAX_DEG) {
                        st = ERR_OVERFLOW;
                        break;
                    }
                    has = 1;
                    pos++;
                }
                if (st != OK) {
                    break;
                }
                if (!has) {
                    st = ERR_SYNTAX;
                    break;
                }
            }
        } else if (!has) {
            st = ERR_SYNTAX;
            break;
        }
        st = poly_add_term(&p, sign * coef, deg);
        if (st != OK) {
            break;
        }
    }
    if (st != OK) {
        poly_free(p);
        return st;
    }
    *out = p;
    return OK;
}

enum status parse_ll(const char *s, long long *out)
{
    long long v = 0;
    int pos = 0;
    int neg = 0;
    int d;

    if (s[0] == '-') {
        neg = 1;
        pos++;
    } else if (s[0] == '+') {
        pos++;
    }
    if (s[pos] == '\0') {
        return ERR_SYNTAX;
    }
    for (; s[pos] != '\0'; pos++) {
        if (s[pos] < '0' || s[pos] > '9') {
            return ERR_SYNTAX;
        }
        d = s[pos] - '0';
        if (v > (LLONG_MAX - d) / 10) {
            return ERR_OVERFLOW;
        }
        v = v * 10 + d;
    }
    *out = neg ? -v : v;
    return OK;
}

int find_op(const char *name)
{
    const char *names[8] = {"Add", "Sub", "Mult", "Div", "Mod", "Eval", "Diff", "Cmps"};
    int i;

    for (i = 0; i < 8; i++) {
        if (strcmp(name, names[i]) == 0) {
            return i;
        }
    }
    return -1;
}

enum status apply(const Call *c, const Term *acc, Term **out)
{
    Term *own_a = NULL;
    Term *own_b = NULL;
    Term *res = NULL;
    Term *quo = NULL;
    Term *rem = NULL;
    const Term *pa = NULL;
    const Term *pb = NULL;
    long long x = 0;
    long long v = 0;
    int op = find_op(c->name);
    enum status st = OK;

    *out = NULL;
    if (op < 0) {
        return ERR_UNKNOWN;
    }

    if (op == OP_DIFF) {
        if (c->count > 1) {
            st = ERR_PARAMS;
        } else if (c->count == 1) {
            st = parse_poly(c->params[0], &own_a);
            pa = own_a;
        } else {
            pa = acc;
        }
        if (st == OK) {
            st = poly_diff(pa, &res);
        }
    } else if (op == OP_EVAL) {
        if (c->count < 1 || c->count > 2) {
            st = ERR_PARAMS;
        } else if (c->count == 2) {
            st = parse_poly(c->params[0], &own_a);
            pa = own_a;
            if (st == OK) {
                st = parse_ll(c->params[1], &x);
            }
        } else {
            pa = acc;
            st = parse_ll(c->params[0], &x);
        }
        if (st == OK) {
            st = poly_eval(pa, x, &v);
        }
        if (st == OK) {
            st = poly_const(v, &res);
        }
    } else {
        if (c->count < 1 || c->count > 2) {
            st = ERR_PARAMS;
        } else if (c->count == 2) {
            st = parse_poly(c->params[0], &own_a);
            pa = own_a;
            if (st == OK) {
                st = parse_poly(c->params[1], &own_b);
            }
        } else {
            pa = acc;
            st = parse_poly(c->params[0], &own_b);
        }
        pb = own_b;
        if (st == OK) {
            if (op == OP_ADD) {
                st = poly_add(pa, pb, &res);
            } else if (op == OP_SUB) {
                st = poly_sub(pa, pb, &res);
            } else if (op == OP_MULT) {
                st = poly_mul(pa, pb, &res);
            } else if (op == OP_DIV || op == OP_MOD) {
                st = poly_divmod(pa, pb, &quo, &rem);
                if (st == OK) {
                    if (op == OP_DIV) {
                        res = quo;
                        poly_free(rem);
                    } else {
                        res = rem;
                        poly_free(quo);
                    }
                }
            } else {
                st = poly_compose(pa, pb, &res);
            }
        }
    }

    poly_free(own_a);
    poly_free(own_b);
    if (st != OK) {
        poly_free(res);
        return st;
    }
    *out = res;
    return OK;
}

int is_space(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
}

int is_letter(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

enum status split_call(const char *s, Call *c)
{
    int i = 0;
    int len;
    int end;
    int k = 0;
    int p = 0;

    c->count = 0;
    while (s[i] != '\0' && s[i] != '(') {
        if (!is_letter(s[i]) || i >= NAME_LEN - 1) {
            return ERR_SYNTAX;
        }
        c->name[i] = s[i];
        i++;
    }
    c->name[i] = '\0';
    if (i == 0 || s[i] != '(') {
        return ERR_SYNTAX;
    }
    i++;
    len = (int)strlen(s);
    if (s[len - 1] != ')') {
        return ERR_SYNTAX;
    }
    end = len - 1;
    if (end == i) {
        return OK;
    }
    for (; i < end; i++) {
        if (s[i] == '(' || s[i] == ')') {
            return ERR_SYNTAX;
        }
        if (s[i] == ',') {
            if (p == 0) {
                return ERR_SYNTAX;
            }
            c->params[k][p] = '\0';
            k++;
            p = 0;
            if (k >= MAX_PARAMS) {
                return ERR_PARAMS;
            }
        } else {
            c->params[k][p] = s[i];
            p++;
        }
    }
    if (p == 0) {
        return ERR_SYNTAX;
    }
    c->params[k][p] = '\0';
    c->count = k + 1;
    return OK;
}

enum status next_instruction(const char *text, size_t size, size_t *pos,
                             char *out, int out_size, int *found)
{
    size_t i = *pos;
    int len;
    char c;

    *found = 0;
    while (i < size) {
        c = text[i];
        if (is_space(c)) {
            i++;
            continue;
        }
        if (c == '%') {
            while (i < size && text[i] != '\n') {
                i++;
            }
            continue;
        }
        if (c == '[') {
            i++;
            while (i < size && text[i] != ']' && text[i] != '[') {
                i++;
            }
            if (i >= size || text[i] == '[') {
                *pos = i;
                return ERR_COMMENT;
            }
            i++;
            continue;
        }
        len = 0;
        while (i < size && text[i] != ';') {
            c = text[i];
            if (c == '%' || c == '[' || c == ']') {
                *pos = i;
                return ERR_SYNTAX;
            }
            if (!is_space(c)) {
                if (len >= out_size - 1) {
                    *pos = i;
                    return ERR_SYNTAX;
                }
                out[len] = c;
                len++;
            }
            i++;
        }
        if (i >= size) {
            *pos = i;
            return ERR_SYNTAX;
        }
        out[len] = '\0';
        *pos = i + 1;
        *found = 1;
        return OK;
    }
    *pos = i;
    return OK;
}

enum status read_file(const char *path, char **buf, size_t *size)
{
    FILE *f;
    char *data = NULL;
    char *tmp;
    size_t len = 0;
    size_t cap = 0;
    size_t got;

    f = fopen(path, "rb");
    if (f == NULL) {
        return ERR_OPEN;
    }
    while (1) {
        if (cap - len < 4097) {
            cap = (cap == 0) ? 8192 : cap * 2;
            tmp = (char *)realloc(data, cap);
            if (tmp == NULL) {
                free(data);
                fclose(f);
                return ERR_MEMORY;
            }
            data = tmp;
        }
        got = fread(data + len, 1, 4096, f);
        len += got;
        if (got < 4096) {
            break;
        }
    }
    if (ferror(f)) {
        free(data);
        fclose(f);
        return ERR_READ;
    }
    fclose(f);
    data[len] = '\0';
    *buf = data;
    *size = len;
    return OK;
}

void print_poly(const Term *p)
{
    const Term *t;
    long long c;
    int first = 1;

    if (p == NULL) {
        printf("0");
        return;
    }
    for (t = p; t != NULL; t = t->next) {
        c = t->coef;
        if (c < 0) {
            printf("-");
            c = -c;
        } else if (!first) {
            printf("+");
        }
        if (t->deg == 0 || c != 1) {
            printf("%lld", c);
        }
        if (t->deg >= 1) {
            printf("x");
        }
        if (t->deg > 1) {
            printf("^%d", t->deg);
        }
        first = 0;
    }
}

int main(int argc, char *argv[])
{
    char *text = NULL;
    char instr[INSTR_LEN];
    Call call;
    Term *acc = NULL;
    Term *res = NULL;
    size_t size = 0;
    size_t pos = 0;
    int found = 0;
    int number = 0;
    int code = 0;
    enum status st;

    if (argc != 2) {
        printf("Error: %s\n", error_text(ERR_ARGS));
        printf("Usage: %s file\n", argv[0]);
        return 1;
    }

    st = read_file(argv[1], &text, &size);
    if (st != OK) {
        printf("%s: error: %s\n", argv[1], error_text(st));
        return 1;
    }

    while (1) {
        st = next_instruction(text, size, &pos, instr, INSTR_LEN, &found);
        if (st != OK) {
            printf("Error: %s\n", error_text(st));
            code = 1;
            break;
        }
        if (!found) {
            break;
        }
        number++;
        res = NULL;
        st = split_call(instr, &call);
        if (st == OK) {
            st = apply(&call, acc, &res);
        }
        if (st == ERR_MEMORY) {
            printf("Error: %s\n", error_text(st));
            code = 1;
            break;
        }
        if (st != OK) {
            printf("%d. error: %s\n", number, error_text(st));
            continue;
        }
        poly_free(acc);
        acc = res;
        printf("%d. %s = ", number, call.name);
        print_poly(acc);
        printf("\n");
    }

    poly_free(acc);
    free(text);
    return code;
}