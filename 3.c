#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>

#define ALPHA 36
#define MAX_NAME 1000
#define MAX_DEG 100000
#define NUM_LEN 64
#define MAX_PARAMS 3
#define CMD_LEN 16

enum status {
    OK,
    ERR_ARGS,
    ERR_OPEN,
    ERR_READ,
    ERR_SYNTAX,
    ERR_END,
    ERR_COMMENT,
    ERR_UNKNOWN,
    ERR_PARAMS,
    ERR_NAME,
    ERR_NUMBER,
    ERR_DEGREE,
    ERR_VAR,
    ERR_DUPLICATE,
    ERR_COMPOSE,
    ERR_OVERFLOW,
    ERR_MEMORY
};

enum command {
    C_ADD,
    C_SUB,
    C_MULT,
    C_EVAL,
    C_PARTDERIV,
    C_CMPS,
    C_GRAD,
    C_ANTIDERIV
};

typedef struct TrieNode {
    struct TrieNode *child[ALPHA];
    int degree;
} TrieNode;

typedef struct {
    char *name;
    int deg;
} Var;

typedef struct {
    Var *items;
    size_t n;
    size_t cap;
} VarList;

typedef struct Mono {
    double coef;
    TrieNode *vars;
    char *key;
    long long total;
    struct Mono *prev;
    struct Mono *next;
} Mono;

typedef struct {
    Mono *head;
    Mono *tail;
} Poly;

typedef struct {
    char *name;
    double value;
} Coord;

typedef struct {
    Coord *items;
    size_t n;
} Point;

typedef struct {
    char name[CMD_LEN];
    char *params[MAX_PARAMS];
    int count;
} Instr;

const char *error_text(enum status st) {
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
    case ERR_END:
        return "instruction is not finished with ';'";
    case ERR_COMMENT:
        return "bad comment (not closed or unexpected ']')";
    case ERR_UNKNOWN:
        return "unknown instruction";
    case ERR_PARAMS:
        return "wrong number of parameters";
    case ERR_NAME:
        return "wrong variable name";
    case ERR_NUMBER:
        return "wrong number";
    case ERR_DEGREE:
        return "wrong degree";
    case ERR_VAR:
        return "value of a variable is not given";
    case ERR_DUPLICATE:
        return "variable is given twice";
    case ERR_COMPOSE:
        return "composition: outer polynomial must have at most one variable";
    case ERR_OVERFLOW:
        return "result is too big";
    case ERR_MEMORY:
        return "no memory";
    default:
        return "unknown error";
    }
}

int is_letter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

int is_digit(char c) {
    return c >= '0' && c <= '9';
}

int valid_name(const char *s) {
    size_t i;
    if (!is_letter(s[0])) {
        return 0;
    }
    for (i = 0; s[i] != '\0'; i++) {
        if (!is_letter(s[i]) && !is_digit(s[i])) {
            return 0;
        }
        if (i >= MAX_NAME) {
            return 0;
        }
    }
    return 1;
}

int char_index(char c) {
    if (c >= 'a' && c <= 'z') {
        return c - 'a';
    }
    if (c >= 'A' && c <= 'Z') {
        return c - 'A';
    }
    if (c >= '0' && c <= '9') {
        return 26 + (c - '0');
    }
    return -1;
}

char index_char(int i) {
    if (i < 26) {
        return (char)('a' + i);
    }
    return (char)('0' + i - 26);
}

char *copy_str(const char *s) {
    size_t n = strlen(s);
    char *p = (char *)malloc(n + 1);
    if (p == NULL) {
        return NULL;
    }
    memcpy(p, s, n + 1);
    return p;
}

TrieNode *trie_new(void) {
    TrieNode *n = (TrieNode *)malloc(sizeof(TrieNode));
    int i;
    if (n == NULL) {
        return NULL;
    }
    for (i = 0; i < ALPHA; i++) {
        n->child[i] = NULL;
    }
    n->degree = 0;
    return n;
}

void trie_free(TrieNode *t) {
    int i;
    if (t == NULL) {
        return;
    }
    for (i = 0; i < ALPHA; i++) {
        trie_free(t->child[i]);
    }
    free(t);
}

int node_empty(const TrieNode *t) {
    int i;
    if (t->degree != 0) {
        return 0;
    }
    for (i = 0; i < ALPHA; i++) {
        if (t->child[i] != NULL) {
            return 0;
        }
    }
    return 1;
}

void trie_prune(TrieNode **path, size_t count) {
    TrieNode *node;
    TrieNode *parent;
    size_t i;
    int k;
    for (i = count; i > 1; i--) {
        node = path[i - 1];
        if (!node_empty(node)) {
            return;
        }
        parent = path[i - 2];
        for (k = 0; k < ALPHA; k++) {
            if (parent->child[k] == node) {
                parent->child[k] = NULL;
                break;
            }
        }
        free(node);
    }
}

enum status trie_add(TrieNode *root, const char *name, int delta) {
    TrieNode *path[MAX_NAME + 1];
    TrieNode *cur = root;
    size_t len;
    size_t i;
    int idx;
    long long d;
    if (!valid_name(name)) {
        return ERR_NAME;
    }
    len = strlen(name);
    path[0] = root;
    for (i = 0; i < len; i++) {
        idx = char_index(name[i]);
        if (cur->child[idx] == NULL) {
            cur->child[idx] = trie_new();
            if (cur->child[idx] == NULL) {
                trie_prune(path, i + 1);
                return ERR_MEMORY;
            }
        }
        cur = cur->child[idx];
        path[i + 1] = cur;
    }
    d = (long long)cur->degree + delta;
    if (d > MAX_DEG || d < -MAX_DEG) {
        trie_prune(path, len + 1);
        return ERR_DEGREE;
    }
    cur->degree = (int)d;
    if (d == 0) {
        trie_prune(path, len + 1);
    }
    return OK;
}

enum status trie_get(const TrieNode *root, const char *name, int *deg) {
    const TrieNode *cur = root;
    size_t i;
    *deg = 0;
    if (!valid_name(name)) {
        return ERR_NAME;
    }
    for (i = 0; name[i] != '\0'; i++) {
        cur = cur->child[char_index(name[i])];
        if (cur == NULL) {
            return OK;
        }
    }
    *deg = cur->degree;
    return OK;
}

TrieNode *trie_copy(const TrieNode *src) {
    TrieNode *n = trie_new();
    int i;
    if (n == NULL) {
        return NULL;
    }
    n->degree = src->degree;
    for (i = 0; i < ALPHA; i++) {
        if (src->child[i] != NULL) {
            n->child[i] = trie_copy(src->child[i]);
            if (n->child[i] == NULL) {
                trie_free(n);
                return NULL;
            }
        }
    }
    return n;
}

void varlist_init(VarList *l) {
    l->items = NULL;
    l->n = 0;
    l->cap = 0;
}

void varlist_free(VarList *l) {
    size_t i;
    for (i = 0; i < l->n; i++) {
        free(l->items[i].name);
    }
    free(l->items);
    varlist_init(l);
}

enum status varlist_push(VarList *l, const char *name, size_t len, int deg) {
    Var *tmp;
    char *copy;
    size_t newcap;
    if (l->n == l->cap) {
        newcap = (l->cap == 0) ? 4 : l->cap * 2;
        tmp = (Var *)realloc(l->items, newcap * sizeof(Var));
        if (tmp == NULL) {
            return ERR_MEMORY;
        }
        l->items = tmp;
        l->cap = newcap;
    }
    copy = (char *)malloc(len + 1);
    if (copy == NULL) {
        return ERR_MEMORY;
    }
    memcpy(copy, name, len);
    copy[len] = '\0';
    l->items[l->n].name = copy;
    l->items[l->n].deg = deg;
    l->n++;
    return OK;
}

enum status walk(const TrieNode *t, char *name, size_t len, VarList *out) {
    int i;
    enum status st;
    if (t->degree != 0) {
        st = varlist_push(out, name, len, t->degree);
        if (st != OK) {
            return st;
        }
    }
    for (i = 0; i < ALPHA; i++) {
        if (t->child[i] != NULL) {
            name[len] = index_char(i);
            st = walk(t->child[i], name, len + 1, out);
            if (st != OK) {
                return st;
            }
        }
    }
    return OK;
}

enum status trie_to_list(const TrieNode *t, VarList *out) {
    char name[MAX_NAME + 2];
    enum status st;
    varlist_init(out);
    st = walk(t, name, 0, out);
    if (st != OK) {
        varlist_free(out);
    }
    return st;
}

void mono_free(Mono *m) {
    trie_free(m->vars);
    free(m->key);
    free(m);
}

enum status mono_new(double coef, TrieNode *vars, Mono **out) {
    VarList list;
    Mono *m;
    char *key;
    size_t size = 1;
    size_t pos = 0;
    size_t i;
    long long total = 0;
    enum status st = trie_to_list(vars, &list);
    if (st != OK) {
        trie_free(vars);
        return st;
    }
    for (i = 0; i < list.n; i++) {
        size += strlen(list.items[i].name) + 16;
        total += list.items[i].deg;
    }
    key = (char *)malloc(size);
    m = (Mono *)malloc(sizeof(Mono));
    if (key == NULL || m == NULL) {
        free(key);
        free(m);
        varlist_free(&list);
        trie_free(vars);
        return ERR_MEMORY;
    }
    key[0] = '\0';
    for (i = 0; i < list.n; i++) {
        if (i > 0) {
            key[pos] = '_';
            pos++;
        }
        if (list.items[i].deg == 1) {
            pos += (size_t)sprintf(key + pos, "%s", list.items[i].name);
        } else {
            pos += (size_t)sprintf(key + pos, "%s^%d", list.items[i].name, list.items[i].deg);
        }
    }
    varlist_free(&list);
    m->coef = coef;
    m->vars = vars;
    m->key = key;
    m->total = total;
    m->prev = NULL;
    m->next = NULL;
    *out = m;
    return OK;
}

int mono_cmp(const Mono *a, const Mono *b) {
    int c;
    if (a->total > b->total) {
        return -1;
    }
    if (a->total < b->total) {
        return 1;
    }
    c = strcmp(a->key, b->key);
    return (c > 0) - (c < 0);
}

void poly_free(Poly *p) {
    Mono *m = p->head;
    Mono *next;
    while (m != NULL) {
        next = m->next;
        mono_free(m);
        m = next;
    }
    p->head = NULL;
    p->tail = NULL;
}

void poly_unlink(Poly *p, Mono *m) {
    if (m->prev != NULL) {
        m->prev->next = m->next;
    } else {
        p->head = m->next;
    }
    if (m->next != NULL) {
        m->next->prev = m->prev;
    } else {
        p->tail = m->prev;
    }
}

enum status poly_add_mono(Poly *p, double coef, TrieNode *vars, double eps) {
    Mono *m;
    Mono *cur;
    double sum;
    int c;
    enum status st;
    if (!isfinite(coef)) {
        trie_free(vars);
        return ERR_OVERFLOW;
    }
    if (fabs(coef) <= eps) {
        trie_free(vars);
        return OK;
    }
    st = mono_new(coef, vars, &m);
    if (st != OK) {
        return st;
    }
    for (cur = p->head; cur != NULL; cur = cur->next) {
        c = mono_cmp(m, cur);
        if (c == 0) {
            sum = cur->coef + m->coef;
            mono_free(m);
            if (!isfinite(sum)) {
                return ERR_OVERFLOW;
            }
            cur->coef = sum;
            if (fabs(sum) <= eps) {
                poly_unlink(p, cur);
                mono_free(cur);
            }
            return OK;
        }
        if (c < 0) {
            m->next = cur;
            m->prev = cur->prev;
            if (cur->prev != NULL) {
                cur->prev->next = m;
            } else {
                p->head = m;
            }
            cur->prev = m;
            return OK;
        }
    }
    m->prev = p->tail;
    m->next = NULL;
    if (p->tail != NULL) {
        p->tail->next = m;
    } else {
        p->head = m;
    }
    p->tail = m;
    return OK;
}

enum status poly_const(double value, double eps, Poly *out) {
    Poly res = {NULL, NULL};
    TrieNode *t = trie_new();
    enum status st;
    if (t == NULL) {
        return ERR_MEMORY;
    }
    st = poly_add_mono(&res, value, t, eps);
    if (st != OK) {
        poly_free(&res);
        return st;
    }
    *out = res;
    return OK;
}

enum status append_scaled(Poly *res, const Poly *src, double k, double eps) {
    const Mono *m;
    TrieNode *t;
    enum status st;
    for (m = src->head; m != NULL; m = m->next) {
        t = trie_copy(m->vars);
        if (t == NULL) {
            return ERR_MEMORY;
        }
        st = poly_add_mono(res, m->coef * k, t, eps);
        if (st != OK) {
            return st;
        }
    }
    return OK;
}

enum status poly_sum(const Poly *a, const Poly *b, double k, double eps, Poly *out) {
    Poly res = {NULL, NULL};
    enum status st = append_scaled(&res, a, 1.0, eps);
    if (st == OK) {
        st = append_scaled(&res, b, k, eps);
    }
    if (st != OK) {
        poly_free(&res);
        return st;
    }
    *out = res;
    return OK;
}

enum status poly_mul(const Poly *a, const Poly *b, double eps, Poly *out) {
    Poly res = {NULL, NULL};
    const Mono *x;
    const Mono *y;
    TrieNode *t;
    VarList list;
    size_t i;
    enum status st = OK;
    for (x = a->head; x != NULL && st == OK; x = x->next) {
        for (y = b->head; y != NULL && st == OK; y = y->next) {
            t = trie_copy(x->vars);
            if (t == NULL) {
                st = ERR_MEMORY;
                break;
            }
            st = trie_to_list(y->vars, &list);
            if (st == OK) {
                for (i = 0; st == OK && i < list.n; i++) {
                    st = trie_add(t, list.items[i].name, list.items[i].deg);
                }
                varlist_free(&list);
            }
            if (st != OK) {
                trie_free(t);
                break;
            }
            st = poly_add_mono(&res, x->coef * y->coef, t, eps);
        }
    }
    if (st != OK) {
        poly_free(&res);
        return st;
    }
    *out = res;
    return OK;
}

enum status poly_pow(const Poly *q, int k, double eps, Poly *out) {
    Poly res = {NULL, NULL};
    Poly tmp;
    int i;
    enum status st = poly_const(1.0, eps, &res);
    for (i = 0; st == OK && i < k; i++) {
        st = poly_mul(&res, q, eps, &tmp);
        if (st == OK) {
            poly_free(&res);
            res = tmp;
        }
    }
    if (st != OK) {
        poly_free(&res);
        return st;
    }
    *out = res;
    return OK;
}

enum status poly_eval(const Poly *p, const Point *pt, double *out) {
    const Mono *m;
    VarList list;
    double sum = 0.0;
    double term;
    size_t i;
    size_t k;
    enum status st;
    for (m = p->head; m != NULL; m = m->next) {
        term = m->coef;
        st = trie_to_list(m->vars, &list);
        if (st != OK) {
            return st;
        }
        for (i = 0; i < list.n; i++) {
            for (k = 0; k < pt->n; k++) {
                if (strcmp(pt->items[k].name, list.items[i].name) == 0) {
                    break;
                }
            }
            if (k == pt->n) {
                varlist_free(&list);
                return ERR_VAR;
            }
            term *= pow(pt->items[k].value, list.items[i].deg);
        }
        varlist_free(&list);
        sum += term;
    }
    if (!isfinite(sum)) {
        return ERR_OVERFLOW;
    }
    *out = sum;
    return OK;
}

enum status poly_deriv(const Poly *p, const char *var, double eps, Poly *out) {
    Poly res = {NULL, NULL};
    const Mono *m;
    TrieNode *t;
    int d = 0;
    enum status st = OK;
    for (m = p->head; m != NULL && st == OK; m = m->next) {
        st = trie_get(m->vars, var, &d);
        if (st != OK || d <= 0) {
            continue;
        }
        t = trie_copy(m->vars);
        if (t == NULL) {
            st = ERR_MEMORY;
            break;
        }
        st = trie_add(t, var, -1);
        if (st != OK) {
            trie_free(t);
            break;
        }
        st = poly_add_mono(&res, m->coef * d, t, eps);
    }
    if (st != OK) {
        poly_free(&res);
        return st;
    }
    *out = res;
    return OK;
}

enum status poly_antideriv(const Poly *p, const char *var, double eps, Poly *out) {
    Poly res = {NULL, NULL};
    const Mono *m;
    TrieNode *t;
    int d = 0;
    enum status st = OK;
    for (m = p->head; m != NULL && st == OK; m = m->next) {
        st = trie_get(m->vars, var, &d);
        if (st != OK) {
            break;
        }
        t = trie_copy(m->vars);
        if (t == NULL) {
            st = ERR_MEMORY;
            break;
        }
        st = trie_add(t, var, 1);
        if (st != OK) {
            trie_free(t);
            break;
        }
        st = poly_add_mono(&res, m->coef / (d + 1), t, eps);
    }
    if (st != OK) {
        poly_free(&res);
        return st;
    }
    *out = res;
    return OK;
}

enum status poly_variables(const Poly *p, VarList *names) {
    TrieNode *set = trie_new();
    VarList list;
    const Mono *m;
    size_t i;
    int d = 0;
    enum status st = OK;
    if (set == NULL) {
        return ERR_MEMORY;
    }
    for (m = p->head; m != NULL && st == OK; m = m->next) {
        st = trie_to_list(m->vars, &list);
        if (st == OK) {
            for (i = 0; st == OK && i < list.n; i++) {
                st = trie_get(set, list.items[i].name, &d);
                if (st == OK && d == 0) {
                    st = trie_add(set, list.items[i].name, 1);
                }
            }
            varlist_free(&list);
        }
    }
    if (st == OK) {
        st = trie_to_list(set, names);
    }
    trie_free(set);
    return st;
}

enum status poly_gradient(const Poly *p, const Point *pt, double eps,
                          VarList *names, double **values) {
    Poly d;
    double *vals;
    size_t i;
    enum status st = poly_variables(p, names);
    if (st != OK) {
        return st;
    }
    vals = (double *)malloc((names->n == 0 ? 1 : names->n) * sizeof(double));
    if (vals == NULL) {
        varlist_free(names);
        return ERR_MEMORY;
    }
    for (i = 0; i < names->n && st == OK; i++) {
        st = poly_deriv(p, names->items[i].name, eps, &d);
        if (st == OK) {
            st = poly_eval(&d, pt, &vals[i]);
            poly_free(&d);
        }
    }
    if (st != OK) {
        varlist_free(names);
        free(vals);
        return st;
    }
    *values = vals;
    return OK;
}

enum status poly_compose(const Poly *p, const Poly *q, double eps, Poly *out) {
    VarList names;
    Poly res = {NULL, NULL};
    Poly pw;
    const Mono *m;
    int k;
    enum status st = poly_variables(p, &names);
    if (st != OK) {
        return st;
    }
    if (names.n > 1) {
        varlist_free(&names);
        return ERR_COMPOSE;
    }
    for (m = p->head; m != NULL && st == OK; m = m->next) {
        k = 0;
        if (names.n == 1) {
            st = trie_get(m->vars, names.items[0].name, &k);
        }
        if (st == OK) {
            st = poly_pow(q, k, eps, &pw);
        }
        if (st == OK) {
            st = append_scaled(&res, &pw, m->coef, eps);
            poly_free(&pw);
        }
    }
    varlist_free(&names);
    if (st != OK) {
        poly_free(&res);
        return st;
    }
    *out = res;
    return OK;
}

void point_free(Point *pt) {
    size_t i;
    for (i = 0; i < pt->n; i++) {
        free(pt->items[i].name);
    }
    free(pt->items);
    pt->items = NULL;
    pt->n = 0;
}

enum status read_name(const char *s, size_t *pos, char *out) {
    size_t n = 0;
    size_t i = *pos;
    if (!is_letter(s[i])) {
        return ERR_NAME;
    }
    while (is_letter(s[i]) || is_digit(s[i])) {
        if (n >= MAX_NAME) {
            return ERR_NAME;
        }
        out[n] = (char)tolower((unsigned char)s[i]);
        n++;
        i++;
    }
    out[n] = '\0';
    *pos = i;
    return OK;
}

enum status parse_var(const char *s, char *out) {
    size_t pos = 0;
    enum status st = read_name(s, &pos, out);
    if (st != OK) {
        return st;
    }
    if (s[pos] != '\0') {
        return ERR_NAME;
    }
    return OK;
}

enum status parse_number(const char *s, size_t *pos, double *out) {
    char buf[NUM_LEN];
    size_t n = 0;
    size_t i = *pos;
    int dots = 0;
    int digits = 0;
    while (is_digit(s[i]) || s[i] == '.') {
        if (s[i] == '.') {
            dots++;
            if (dots > 1) {
                return ERR_NUMBER;
            }
        } else {
            digits++;
        }
        if (n >= NUM_LEN - 1) {
            return ERR_NUMBER;
        }
        buf[n] = s[i];
        n++;
        i++;
    }
    if (digits == 0) {
        return ERR_NUMBER;
    }
    buf[n] = '\0';
    *out = strtod(buf, NULL);
    if (!isfinite(*out)) {
        return ERR_NUMBER;
    }
    *pos = i;
    return OK;
}

enum status parse_power(const char *s, size_t *pos, int *out) {
    long long v = 0;
    int neg = 0;
    int digits = 0;
    size_t i = *pos;
    if (s[i] == '-') {
        neg = 1;
        i++;
    } else if (s[i] == '+') {
        i++;
    }
    while (is_digit(s[i])) {
        v = v * 10 + (s[i] - '0');
        if (v > MAX_DEG) {
            return ERR_DEGREE;
        }
        digits++;
        i++;
    }
    if (digits == 0) {
        return ERR_SYNTAX;
    }
    *out = neg ? -(int)v : (int)v;
    *pos = i;
    return OK;
}

enum status parse_term(const char *s, size_t *pos, double *coef, TrieNode **vars) {
    char name[MAX_NAME + 1];
    TrieNode *t = trie_new();
    VarList list;
    double c = 1.0;
    double num;
    int power;
    int sign_ok = 0;
    int more = 1;
    size_t i;
    enum status st = OK;
    if (t == NULL) {
        return ERR_MEMORY;
    }
    if (s[*pos] == '_') {
        (*pos)++;
    }
    while (more && st == OK) {
        if (sign_ok && (s[*pos] == '-' || s[*pos] == '+')) {
            if (s[*pos] == '-') {
                c = -c;
            }
            (*pos)++;
        }
        sign_ok = 0;
        if (is_digit(s[*pos]) || s[*pos] == '.') {
            st = parse_number(s, pos, &num);
            if (st != OK) {
                break;
            }
            c *= num;
            if (is_letter(s[*pos])) {
                continue;
            }
        } else if (is_letter(s[*pos])) {
            st = read_name(s, pos, name);
            if (st != OK) {
                break;
            }
            power = 1;
            if (s[*pos] == '^') {
                (*pos)++;
                st = parse_power(s, pos, &power);
                if (st != OK) {
                    break;
                }
            }
            st = trie_add(t, name, power);
            if (st != OK) {
                break;
            }
        } else {
            st = ERR_SYNTAX;
            break;
        }
        if (s[*pos] == '_' || s[*pos] == '*') {
            (*pos)++;
            sign_ok = 1;
        } else {
            more = 0;
        }
    }
    if (st == OK && !isfinite(c)) {
        st = ERR_OVERFLOW;
    }
    if (st == OK) {
        st = trie_to_list(t, &list);
        if (st == OK) {
            for (i = 0; i < list.n; i++) {
                if (list.items[i].deg < 0) {
                    st = ERR_DEGREE;
                }
            }
            varlist_free(&list);
        }
    }
    if (st != OK) {
        trie_free(t);
        return st;
    }
    *coef = c;
    *vars = t;
    return OK;
}

enum status parse_poly(const char *s, double eps, Poly *out) {
    Poly p = {NULL, NULL};
    TrieNode *t;
    size_t pos = 0;
    double coef;
    int sign;
    enum status st = OK;
    if (s[0] == '\0') {
        return ERR_SYNTAX;
    }
    while (1) {
        sign = 1;
        if (s[pos] == '+') {
            pos++;
        } else if (s[pos] == '-') {
            sign = -1;
            pos++;
        }
        st = parse_term(s, &pos, &coef, &t);
        if (st != OK) {
            break;
        }
        st = poly_add_mono(&p, sign * coef, t, eps);
        if (st != OK) {
            break;
        }
        if (s[pos] == '\0') {
            break;
        }
        if (s[pos] != '+' && s[pos] != '-') {
            st = ERR_SYNTAX;
            break;
        }
    }
    if (st != OK) {
        poly_free(&p);
        return st;
    }
    *out = p;
    return OK;
}

enum status parse_point(const char *s, Point *pt) {
    char name[MAX_NAME + 1];
    size_t len = strlen(s);
    size_t pos = 1;
    size_t k;
    double v;
    int neg;
    Coord *tmp;
    enum status st = OK;
    pt->items = NULL;
    pt->n = 0;
    if (len < 2 || s[0] != '{' || s[len - 1] != '}') {
        return ERR_SYNTAX;
    }
    if (len == 2) {
        return OK;
    }
    while (1) {
        st = read_name(s, &pos, name);
        if (st != OK) {
            break;
        }
        if (s[pos] != ':') {
            st = ERR_SYNTAX;
            break;
        }
        pos++;
        neg = 0;
        if (s[pos] == '-') {
            neg = 1;
            pos++;
        } else if (s[pos] == '+') {
            pos++;
        }
        st = parse_number(s, &pos, &v);
        if (st != OK) {
            break;
        }
        if (neg) {
            v = -v;
        }
        for (k = 0; k < pt->n; k++) {
            if (strcmp(pt->items[k].name, name) == 0) {
                st = ERR_DUPLICATE;
            }
        }
        if (st != OK) {
            break;
        }
        tmp = (Coord *)realloc(pt->items, (pt->n + 1) * sizeof(Coord));
        if (tmp == NULL) {
            st = ERR_MEMORY;
            break;
        }
        pt->items = tmp;
        pt->items[pt->n].name = copy_str(name);
        if (pt->items[pt->n].name == NULL) {
            st = ERR_MEMORY;
            break;
        }
        pt->items[pt->n].value = v;
        pt->n++;
        if (pos == len - 1) {
            break;
        }
        if (s[pos] != ',') {
            st = ERR_SYNTAX;
            break;
        }
        pos++;
    }
    if (st == OK && pos != len - 1) {
        st = ERR_SYNTAX;
    }
    if (st != OK) {
        point_free(pt);
    }
    return st;
}

enum status strip_comments(const char *in, size_t size, char **out) {
    char *res = (char *)malloc(size + 1);
    size_t i;
    size_t n = 0;
    int depth = 0;
    int line = 0;
    char c;
    if (res == NULL) {
        return ERR_MEMORY;
    }
    for (i = 0; i < size; i++) {
        c = in[i];
        if (line) {
            if (c == '\n') {
                line = 0;
            }
            continue;
        }
        if (depth > 0) {
            if (c == '[') {
                depth++;
            } else if (c == ']') {
                depth--;
            }
            continue;
        }
        if (c == '%') {
            line = 1;
        } else if (c == '[') {
            depth = 1;
        } else if (c == ']') {
            free(res);
            return ERR_COMMENT;
        } else if (!isspace((unsigned char)c)) {
            res[n] = c;
            n++;
        }
    }
    if (depth > 0) {
        free(res);
        return ERR_COMMENT;
    }
    res[n] = '\0';
    *out = res;
    return OK;
}

enum status split_instruction(char *s, Instr *in) {
    size_t len = strlen(s);
    size_t i = 0;
    size_t k;
    int depth = 0;
    in->count = 0;
    while (is_letter(s[i])) {
        if (i >= CMD_LEN - 1) {
            return ERR_UNKNOWN;
        }
        in->name[i] = s[i];
        i++;
    }
    in->name[i] = '\0';
    if (i == 0 || s[i] != '(' || s[len - 1] != ')') {
        return ERR_SYNTAX;
    }
    s[len - 1] = '\0';
    i++;
    if (s[i] == '\0') {
        return OK;
    }
    in->params[0] = s + i;
    in->count = 1;
    for (k = i; s[k] != '\0'; k++) {
        if (s[k] == '{') {
            depth++;
        } else if (s[k] == '}') {
            depth--;
            if (depth < 0) {
                return ERR_SYNTAX;
            }
        } else if (s[k] == ',' && depth == 0) {
            if (in->count == MAX_PARAMS) {
                return ERR_PARAMS;
            }
            s[k] = '\0';
            in->params[in->count] = s + k + 1;
            in->count++;
        }
    }
    if (depth != 0) {
        return ERR_SYNTAX;
    }
    for (k = 0; k < (size_t)in->count; k++) {
        if (in->params[k][0] == '\0') {
            return ERR_SYNTAX;
        }
    }
    return OK;
}

int find_command(const char *name) {
    const char *names[8] = {"Add", "Sub", "Mult", "Eval", "PartDeriv", "Cmps", "Grad", "Antideriv"};
    int i;
    for (i = 0; i < 8; i++) {
        if (strcmp(name, names[i]) == 0) {
            return i;
        }
    }
    return -1;
}

void print_poly(const Poly *p, double eps) {
    const Mono *m;
    double c;
    int first = 1;
    if (p->head == NULL) {
        printf("0");
        return;
    }
    for (m = p->head; m != NULL; m = m->next) {
        c = m->coef;
        if (c < 0.0) {
            printf("-");
            c = -c;
        } else if (!first) {
            printf("+");
        }
        first = 0;
        if (m->key[0] == '\0') {
            printf("%.10g", c);
        } else {
            if (fabs(c - 1.0) > eps) {
                printf("%.10g*", c);
            }
            printf("%s", m->key);
        }
    }
}

enum status run_instruction(char *text, Poly *acc, double eps, int number) {
    Instr in;
    Poly own = {NULL, NULL};
    Poly second = {NULL, NULL};
    Poly res = {NULL, NULL};
    Point pt = {NULL, 0};
    VarList names;
    double *values = NULL;
    double value = 0.0;
    char var[MAX_NAME + 1];
    const Poly *first = acc;
    const char *last;
    size_t i;
    int cmd;
    enum status st = split_instruction(text, &in);
    varlist_init(&names);
    if (st != OK) {
        return st;
    }
    cmd = find_command(in.name);
    if (cmd < 0) {
        return ERR_UNKNOWN;
    }
    if (in.count < 1 || in.count > 2) {
        return ERR_PARAMS;
    }
    last = in.params[in.count - 1];
    if (in.count == 2) {
        st = parse_poly(in.params[0], eps, &own);
        if (st != OK) {
            return st;
        }
        first = &own;
    }
    switch (cmd) {
    case C_ADD:
    case C_SUB:
    case C_MULT:
    case C_CMPS:
        st = parse_poly(last, eps, &second);
        if (st != OK) {
            break;
        }
        if (cmd == C_ADD) {
            st = poly_sum(first, &second, 1.0, eps, &res);
        } else if (cmd == C_SUB) {
            st = poly_sum(first, &second, -1.0, eps, &res);
        } else if (cmd == C_MULT) {
            st = poly_mul(first, &second, eps, &res);
        } else {
            st = poly_compose(first, &second, eps, &res);
        }
        break;
    case C_EVAL:
        st = parse_point(last, &pt);
        if (st == OK) {
            st = poly_eval(first, &pt, &value);
        }
        if (st == OK) {
            st = poly_const(value, eps, &res);
        }
        break;
    case C_PARTDERIV:
    case C_ANTIDERIV:
        st = parse_var(last, var);
        if (st != OK) {
            break;
        }
        if (cmd == C_PARTDERIV) {
            st = poly_deriv(first, var, eps, &res);
        } else {
            st = poly_antideriv(first, var, eps, &res);
        }
        break;
    default:
        st = parse_point(last, &pt);
        if (st == OK) {
            st = poly_gradient(first, &pt, eps, &names, &values);
        }
        if (st == OK) {
            printf("%d. Grad = (", number);
            for (i = 0; i < names.n; i++) {
                if (i > 0) {
                    printf(", ");
                }
                printf("%s: %.10g", names.items[i].name, values[i]);
            }
            printf(")\n");
            varlist_free(&names);
            free(values);
        }
        break;
    }
    poly_free(&own);
    poly_free(&second);
    point_free(&pt);
    if (st != OK) {
        poly_free(&res);
        return st;
    }
    if (cmd != C_GRAD) {
        poly_free(acc);
        *acc = res;
        printf("%d. %s = ", number, in.name);
        print_poly(acc, eps);
        printf("\n");
    }
    return OK;
}

enum status read_file(const char *path, char **buf, size_t *size) {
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

int main(int argc, char *argv[]) {
    char *raw = NULL;
    char *text = NULL;
    char *pos;
    char *semi;
    size_t size = 0;
    Poly acc = {NULL, NULL};
    const double eps = 1e-9;
    int number = 0;
    int code = 0;
    enum status st;
    if (argc != 2) {
        printf("Error: %s\n", error_text(ERR_ARGS));
        printf("Usage: %s instructions_file\n", argv[0]);
        return 1;
    }
    st = read_file(argv[1], &raw, &size);
    if (st != OK) {
        printf("%s: error: %s\n", argv[1], error_text(st));
        return 1;
    }
    st = strip_comments(raw, size, &text);
    free(raw);
    if (st != OK) {
        printf("Error: %s\n", error_text(st));
        return 1;
    }
    pos = text;
    while (*pos != '\0') {
        semi = strchr(pos, ';');
        if (semi == NULL) {
            number++;
            printf("%d. error: %s\n", number, error_text(ERR_END));
            break;
        }
        *semi = '\0';
        if (pos[0] != '\0') {
            number++;
            st = run_instruction(pos, &acc, eps, number);
            if (st == ERR_MEMORY) {
                printf("%d. error: %s\n", number, error_text(st));
                code = 1;
                break;
            }
            if (st != OK) {
                printf("%d. error: %s\n", number, error_text(st));
            }
        }
        pos = semi + 1;
    }
    poly_free(&acc);
    free(text);
    return code;
}