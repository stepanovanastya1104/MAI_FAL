#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <time.h>

#define LINE_LEN 4096
#define PATH_LEN 1024
#define NAME_LEN 32
#define MAX_DEPTH 1000
#define MAX_TABLE_VARS 16
#define RANDOM_NAME_LEN 12
#define NAME_TRIES 100

enum status {
    OK,
    ERR_NULL,
    ERR_ARGS,
    ERR_OPEN,
    ERR_READ,
    ERR_WRITE,
    ERR_MEMORY,
    ERR_PATH,
    ERR_LINE_LEN,
    ERR_CHAR,
    ERR_NUMBER,
    ERR_NAME_LEN,
    ERR_PAREN_CLOSE,
    ERR_PAREN_OPEN,
    ERR_SYNTAX,
    ERR_DEPTH,
    ERR_DIV_ZERO,
    ERR_NEG_EXP,
    ERR_OVERFLOW,
    ERR_NO_VALUE,
    ERR_EMPTY_STACK,
    ERR_TOO_MANY_VARS,
    ERR_EOF
};

enum mode { M_NONE, M_TABLE, M_CALC };

enum { T_NUM, T_VAR, T_UN, T_BIN };

enum { B_AND, B_OR, B_IMPL, B_COIMPL, B_XOR, B_EQV, B_SHEFFER, B_WEBB, B_NOT };

enum { TK_NUM, TK_VAR, TK_OP, TK_LP, TK_RP };

typedef struct Node {
    int type;
    int op;
    long long value;
    char name[NAME_LEN];
    struct Node *left;
    struct Node *right;
} Node;

typedef struct SNode {
    long long value;
    struct SNode *next;
} SNode;

typedef struct {
    SNode *top;
    size_t size;
} Stack;

typedef struct {
    int type;
    char op;
    long long value;
    char name[NAME_LEN];
} Token;

typedef struct {
    const Token *t;
    size_t n;
    size_t pos;
} Parser;

typedef struct {
    int type;
    int op;
    long long value;
    char name[NAME_LEN];
} Item;

typedef struct {
    Node *root;
    Item *rpn;
    size_t count;
} Compiled;

typedef struct {
    char name[NAME_LEN];
    long long value;
} VarValue;

typedef struct {
    VarValue *items;
    size_t n;
    size_t cap;
} VarTable;

typedef struct {
    const char *s;
    size_t pos;
    int present[256];
} BParser;

typedef struct {
    FILE *f;
    char path[PATH_LEN];
    int count;
} Report;

enum status parse_expr(Parser *p, int depth, Node **out);
enum status parse_term(Parser *p, int depth, Node **out);
enum status parse_unary(Parser *p, int depth, Node **out);
enum status parse_power(Parser *p, int depth, Node **out);
enum status parse_atom(Parser *p, int depth, Node **out);
enum status parse_blevel(BParser *p, int level, int depth, Node **out);
enum status parse_bunary(BParser *p, int depth, Node **out);

const char *error_text(enum status st) {
    switch (st) {
    case OK:
        return "all ok";
    case ERR_NULL:
        return "null pointer";
    case ERR_ARGS:
        return "wrong arguments";
    case ERR_OPEN:
        return "can not open file";
    case ERR_READ:
        return "can not read file";
    case ERR_WRITE:
        return "can not write file";
    case ERR_MEMORY:
        return "no memory";
    case ERR_PATH:
        return "file path is too long";
    case ERR_LINE_LEN:
        return "line is too long";
    case ERR_CHAR:
        return "unexpected character";
    case ERR_NUMBER:
        return "wrong number";
    case ERR_NAME_LEN:
        return "variable name is too long";
    case ERR_PAREN_CLOSE:
        return "closing parenthesis without matching opening one";
    case ERR_PAREN_OPEN:
        return "opening parenthesis is not closed";
    case ERR_SYNTAX:
        return "wrong expression syntax";
    case ERR_DEPTH:
        return "expression is nested too deeply";
    case ERR_DIV_ZERO:
        return "division by zero";
    case ERR_NEG_EXP:
        return "negative exponent";
    case ERR_OVERFLOW:
        return "result does not fit into 64 bits";
    case ERR_NO_VALUE:
        return "value of a variable is not given";
    case ERR_EMPTY_STACK:
        return "stack is empty";
    case ERR_TOO_MANY_VARS:
        return "too many variables (max 16)";
    case ERR_EOF:
        return "end of input";
    default:
        return "unknown error";
    }
}

int is_digit(char c) {
    return c >= '0' && c <= '9';
}

int is_letter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

int is_blank(const char *s) {
    while (*s != '\0') {
        if (*s != ' ' && *s != '\t' && *s != '\r' && *s != '\n') {
            return 0;
        }
        s++;
    }
    return 1;
}

void tree_free(Node *t) {
    if (t == NULL) {
        return;
    }
    tree_free(t->left);
    tree_free(t->right);
    free(t);
}

Node *make_node(int type, int op, long long value, const char *name, Node *left, Node *right) {
    Node *n = (Node *)malloc(sizeof(Node));
    if (n == NULL) {
        tree_free(left);
        tree_free(right);
        return NULL;
    }
    n->type = type;
    n->op = op;
    n->value = value;
    if (name != NULL) {
        strcpy(n->name, name);
    } else {
        n->name[0] = '\0';
    }
    n->left = left;
    n->right = right;
    return n;
}

size_t count_nodes(const Node *t) {
    if (t == NULL) {
        return 0;
    }
    return 1 + count_nodes(t->left) + count_nodes(t->right);
}

void stack_init(Stack *s) {
    s->top = NULL;
    s->size = 0;
}

enum status stack_push(Stack *s, long long v) {
    SNode *n;
    if (s == NULL) {
        return ERR_NULL;
    }
    n = (SNode *)malloc(sizeof(SNode));
    if (n == NULL) {
        return ERR_MEMORY;
    }
    n->value = v;
    n->next = s->top;
    s->top = n;
    s->size++;
    return OK;
}

enum status stack_pop(Stack *s, long long *out) {
    SNode *n;
    if (s == NULL || out == NULL) {
        return ERR_NULL;
    }
    if (s->top == NULL) {
        return ERR_EMPTY_STACK;
    }
    n = s->top;
    *out = n->value;
    s->top = n->next;
    free(n);
    s->size--;
    return OK;
}

void stack_free(Stack *s) {
    long long v;
    while (s->top != NULL) {
        stack_pop(s, &v);
    }
}

enum status safe_add(long long a, long long b, long long *out) {
    if ((b > 0 && a > LLONG_MAX - b) || (b < 0 && a < LLONG_MIN - b)) {
        return ERR_OVERFLOW;
    }
    *out = a + b;
    return OK;
}

enum status safe_sub(long long a, long long b, long long *out) {
    if ((b < 0 && a > LLONG_MAX + b) || (b > 0 && a < LLONG_MIN + b)) {
        return ERR_OVERFLOW;
    }
    *out = a - b;
    return OK;
}

enum status safe_mul(long long a, long long b, long long *out) {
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
        } else if (a < LLONG_MAX / b) {
            return ERR_OVERFLOW;
        }
    }
    *out = a * b;
    return OK;
}

enum status safe_div(long long a, long long b, long long *out) {
    if (b == 0) {
        return ERR_DIV_ZERO;
    }
    if (a == LLONG_MIN && b == -1) {
        return ERR_OVERFLOW;
    }
    *out = a / b;
    return OK;
}

enum status safe_mod(long long a, long long b, long long *out) {
    if (b == 0) {
        return ERR_DIV_ZERO;
    }
    if (b == -1) {
        *out = 0;
        return OK;
    }
    *out = a % b;
    return OK;
}

enum status safe_pow(long long base, long long exp, long long *out) {
    long long r = 1;
    long long b = base;
    long long e = exp;
    enum status st;
    if (exp < 0) {
        return ERR_NEG_EXP;
    }
    while (e > 0) {
        if (e & 1) {
            st = safe_mul(r, b, &r);
            if (st != OK) {
                return st;
            }
        }
        e >>= 1;
        if (e > 0) {
            st = safe_mul(b, b, &b);
            if (st != OK) {
                return st;
            }
        }
    }
    *out = r;
    return OK;
}

enum status safe_neg(long long a, long long *out) {
    if (a == LLONG_MIN) {
        return ERR_OVERFLOW;
    }
    *out = -a;
    return OK;
}

enum status apply_binary(int op, long long a, long long b, long long *out) {
    switch (op) {
    case '+':
        return safe_add(a, b, out);
    case '-':
        return safe_sub(a, b, out);
    case '*':
        return safe_mul(a, b, out);
    case '/':
        return safe_div(a, b, out);
    case '%':
        return safe_mod(a, b, out);
    case '^':
        return safe_pow(a, b, out);
    default:
        return ERR_SYNTAX;
    }
}

enum status tokenize(const char *s, Token **out, size_t *count) {
    Token *t;
    size_t n = 0;
    size_t i = 0;
    size_t k;
    size_t len;
    long long v;
    int d;
    char c;
    if (s == NULL || out == NULL || count == NULL) {
        return ERR_NULL;
    }
    len = strlen(s);
    t = (Token *)malloc((len + 1) * sizeof(Token));
    if (t == NULL) {
        return ERR_MEMORY;
    }
    while (s[i] != '\0') {
        c = s[i];
        if (c == ' ' || c == '\t' || c == '\r') {
            i++;
        } else if (is_digit(c)) {
            v = 0;
            while (is_digit(s[i])) {
                d = s[i] - '0';
                if (v > (LLONG_MAX - d) / 10) {
                    free(t);
                    return ERR_NUMBER;
                }
                v = v * 10 + d;
                i++;
            }
            t[n].type = TK_NUM;
            t[n].value = v;
            n++;
        } else if (is_letter(c) || c == '_') {
            k = 0;
            while (is_letter(s[i]) || is_digit(s[i]) || s[i] == '_') {
                if (k >= NAME_LEN - 1) {
                    free(t);
                    return ERR_NAME_LEN;
                }
                t[n].name[k] = s[i];
                k++;
                i++;
            }
            t[n].name[k] = '\0';
            t[n].type = TK_VAR;
            n++;
        } else if (strchr("+-*/%^", c) != NULL) {
            t[n].type = TK_OP;
            t[n].op = c;
            n++;
            i++;
        } else if (c == '(') {
            t[n].type = TK_LP;
            n++;
            i++;
        } else if (c == ')') {
            t[n].type = TK_RP;
            n++;
            i++;
        } else {
            free(t);
            return ERR_CHAR;
        }
    }
    *out = t;
    *count = n;
    return OK;
}

enum status check_balance(const Token *t, size_t n) {
    Stack s;
    long long tmp;
    size_t i;
    enum status st = OK;
    stack_init(&s);
    for (i = 0; i < n && st == OK; i++) {
        if (t[i].type == TK_LP) {
            st = stack_push(&s, 1);
        } else if (t[i].type == TK_RP) {
            st = stack_pop(&s, &tmp);
            if (st == ERR_EMPTY_STACK) {
                st = ERR_PAREN_CLOSE;
            }
        }
    }
    if (st == OK && s.size > 0) {
        st = ERR_PAREN_OPEN;
    }
    stack_free(&s);
    return st;
}

int is_op(const Parser *p, const char *ops) {
    return p->pos < p->n && p->t[p->pos].type == TK_OP &&
           strchr(ops, p->t[p->pos].op) != NULL;
}

enum status parse_expr(Parser *p, int depth, Node **out) {
    Node *left = NULL;
    Node *right = NULL;
    Node *n;
    int op;
    enum status st = parse_term(p, depth, &left);
    if (st != OK) {
        return st;
    }
    while (is_op(p, "+-")) {
        op = p->t[p->pos].op;
        p->pos++;
        st = parse_term(p, depth, &right);
        if (st != OK) {
            tree_free(left);
            return st;
        }
        n = make_node(T_BIN, op, 0, NULL, left, right);
        if (n == NULL) {
            return ERR_MEMORY;
        }
        left = n;
        right = NULL;
    }
    *out = left;
    return OK;
}

enum status parse_term(Parser *p, int depth, Node **out) {
    Node *left = NULL;
    Node *right = NULL;
    Node *n;
    int op;
    enum status st = parse_unary(p, depth, &left);
    if (st != OK) {
        return st;
    }
    while (is_op(p, "*/%")) {
        op = p->t[p->pos].op;
        p->pos++;
        st = parse_unary(p, depth, &right);
        if (st != OK) {
            tree_free(left);
            return st;
        }
        n = make_node(T_BIN, op, 0, NULL, left, right);
        if (n == NULL) {
            return ERR_MEMORY;
        }
        left = n;
        right = NULL;
    }
    *out = left;
    return OK;
}

enum status parse_unary(Parser *p, int depth, Node **out) {
    Node *child = NULL;
    Node *n;
    enum status st;
    if (depth > MAX_DEPTH) {
        return ERR_DEPTH;
    }
    if (is_op(p, "-")) {
        p->pos++;
        st = parse_unary(p, depth + 1, &child);
        if (st != OK) {
            return st;
        }
        n = make_node(T_UN, 'n', 0, NULL, child, NULL);
        if (n == NULL) {
            return ERR_MEMORY;
        }
        *out = n;
        return OK;
    }
    return parse_power(p, depth, out);
}

enum status parse_power(Parser *p, int depth, Node **out) {
    Node *base = NULL;
    Node *exp = NULL;
    Node *n;
    enum status st = parse_atom(p, depth, &base);
    if (st != OK) {
        return st;
    }
    if (is_op(p, "^")) {
        p->pos++;
        st = parse_unary(p, depth + 1, &exp);
        if (st != OK) {
            tree_free(base);
            return st;
        }
        n = make_node(T_BIN, '^', 0, NULL, base, exp);
        if (n == NULL) {
            return ERR_MEMORY;
        }
        *out = n;
        return OK;
    }
    *out = base;
    return OK;
}

enum status parse_atom(Parser *p, int depth, Node **out) {
    const Token *tk;
    Node *n;
    Node *inner = NULL;
    enum status st;
    if (p->pos >= p->n) {
        return ERR_SYNTAX;
    }
    tk = &p->t[p->pos];
    if (tk->type == TK_NUM) {
        n = make_node(T_NUM, 0, tk->value, NULL, NULL, NULL);
        if (n == NULL) {
            return ERR_MEMORY;
        }
        p->pos++;
        *out = n;
        return OK;
    }
    if (tk->type == TK_VAR) {
        n = make_node(T_VAR, 0, 0, tk->name, NULL, NULL);
        if (n == NULL) {
            return ERR_MEMORY;
        }
        p->pos++;
        *out = n;
        return OK;
    }
    if (tk->type == TK_LP) {
        p->pos++;
        st = parse_expr(p, depth + 1, &inner);
        if (st != OK) {
            return st;
        }
        if (p->pos >= p->n || p->t[p->pos].type != TK_RP) {
            tree_free(inner);
            return ERR_SYNTAX;
        }
        p->pos++;
        *out = inner;
        return OK;
    }
    return ERR_SYNTAX;
}

enum status build_tree(const Token *t, size_t n, Node **root) {
    Parser p;
    Node *r = NULL;
    enum status st;
    p.t = t;
    p.n = n;
    p.pos = 0;
    st = parse_expr(&p, 0, &r);
    if (st != OK) {
        return st;
    }
    if (p.pos != n) {
        tree_free(r);
        return ERR_SYNTAX;
    }
    *root = r;
    return OK;
}

void rpn_fill(const Node *t, Item *arr, size_t *pos) {
    if (t == NULL) {
        return;
    }
    rpn_fill(t->left, arr, pos);
    rpn_fill(t->right, arr, pos);
    arr[*pos].type = t->type;
    arr[*pos].op = t->op;
    arr[*pos].value = t->value;
    strcpy(arr[*pos].name, t->name);
    (*pos)++;
}

enum status build_rpn(const Node *root, Item **out, size_t *count) {
    size_t n = count_nodes(root);
    size_t pos = 0;
    Item *arr;
    if (n == 0) {
        return ERR_SYNTAX;
    }
    arr = (Item *)malloc(n * sizeof(Item));
    if (arr == NULL) {
        return ERR_MEMORY;
    }
    rpn_fill(root, arr, &pos);
    *out = arr;
    *count = n;
    return OK;
}

void compiled_free(Compiled *c) {
    tree_free(c->root);
    free(c->rpn);
    c->root = NULL;
    c->rpn = NULL;
    c->count = 0;
}

enum status compile_expression(const char *expr, Compiled *c) {
    Token *tokens = NULL;
    size_t n = 0;
    enum status st;
    c->root = NULL;
    c->rpn = NULL;
    c->count = 0;
    st = tokenize(expr, &tokens, &n);
    if (st == OK) {
        st = check_balance(tokens, n);
    }
    if (st == OK) {
        st = build_tree(tokens, n, &c->root);
    }
    if (st == OK) {
        st = build_rpn(c->root, &c->rpn, &c->count);
    }
    free(tokens);
    if (st != OK) {
        compiled_free(c);
    }
    return st;
}

int vars_find(const VarTable *t, const char *name, long long *value) {
    size_t i;
    for (i = 0; i < t->n; i++) {
        if (strcmp(t->items[i].name, name) == 0) {
            *value = t->items[i].value;
            return 1;
        }
    }
    return 0;
}

enum status vars_add(VarTable *t, const char *name, long long value) {
    VarValue *tmp;
    size_t newcap;
    if (t->n == t->cap) {
        newcap = (t->cap == 0) ? 8 : t->cap * 2;
        tmp = (VarValue *)realloc(t->items, newcap * sizeof(VarValue));
        if (tmp == NULL) {
            return ERR_MEMORY;
        }
        t->items = tmp;
        t->cap = newcap;
    }
    strcpy(t->items[t->n].name, name);
    t->items[t->n].value = value;
    t->n++;
    return OK;
}

void vars_free(VarTable *t) {
    free(t->items);
    t->items = NULL;
    t->n = 0;
    t->cap = 0;
}

enum status eval_rpn(const Item *items, size_t count, const VarTable *vars, long long *result) {
    Stack s;
    long long a = 0;
    long long b = 0;
    long long r = 0;
    size_t i;
    enum status st = OK;
    if (items == NULL || vars == NULL || result == NULL) {
        return ERR_NULL;
    }
    stack_init(&s);
    for (i = 0; i < count && st == OK; i++) {
        if (items[i].type == T_NUM) {
            st = stack_push(&s, items[i].value);
        } else if (items[i].type == T_VAR) {
            if (!vars_find(vars, items[i].name, &r)) {
                st = ERR_NO_VALUE;
            } else {
                st = stack_push(&s, r);
            }
        } else if (items[i].type == T_UN) {
            st = stack_pop(&s, &a);
            if (st == OK) {
                st = safe_neg(a, &r);
            }
            if (st == OK) {
                st = stack_push(&s, r);
            }
        } else {
            st = stack_pop(&s, &b);
            if (st == OK) {
                st = stack_pop(&s, &a);
            }
            if (st == OK) {
                st = apply_binary(items[i].op, a, b, &r);
            }
            if (st == OK) {
                st = stack_push(&s, r);
            }
        }
    }
    if (st == OK) {
        st = stack_pop(&s, result);
    }
    if (st == OK && s.size != 0) {
        st = ERR_SYNTAX;
    }
    stack_free(&s);
    return st;
}

void b_skip(BParser *p) {
    while (p->s[p->pos] == ' ' || p->s[p->pos] == '\t' || p->s[p->pos] == '\r') {
        p->pos++;
    }
}

int b_peek(const BParser *p, int *op, int *level, size_t *len) {
    const char *c = p->s + p->pos;
    *len = 1;
    if (c[0] == '-' && c[1] == '>') {
        *op = B_IMPL;
        *level = 1;
        *len = 2;
        return 1;
    }
    if (c[0] == '<' && c[1] == '>') {
        *op = B_XOR;
        *level = 1;
        *len = 2;
        return 1;
    }
    if (c[0] == '+' && c[1] == '>') {
        *op = B_COIMPL;
        *level = 2;
        *len = 2;
        return 1;
    }
    switch (c[0]) {
    case '|':
        *op = B_OR;
        *level = 1;
        return 1;
    case '=':
        *op = B_EQV;
        *level = 1;
        return 1;
    case '&':
        *op = B_AND;
        *level = 2;
        return 1;
    case '?':
        *op = B_SHEFFER;
        *level = 2;
        return 1;
    case '!':
        *op = B_WEBB;
        *level = 2;
        return 1;
    default:
        return 0;
    }
}

enum status parse_blevel(BParser *p, int level, int depth, Node **out) {
    Node *left = NULL;
    Node *right = NULL;
    Node *n;
    int op = 0;
    int lv = 0;
    size_t len = 0;
    enum status st;
    if (level == 2) {
        st = parse_bunary(p, depth, &left);
    } else {
        st = parse_blevel(p, 2, depth, &left);
    }
    if (st != OK) {
        return st;
    }
    while (1) {
        b_skip(p);
        if (!b_peek(p, &op, &lv, &len) || lv != level) {
            break;
        }
        p->pos += len;
        if (level == 2) {
            st = parse_bunary(p, depth, &right);
        } else {
            st = parse_blevel(p, 2, depth, &right);
        }
        if (st != OK) {
            tree_free(left);
            return st;
        }
        n = make_node(T_BIN, op, 0, NULL, left, right);
        if (n == NULL) {
            return ERR_MEMORY;
        }
        left = n;
        right = NULL;
    }
    *out = left;
    return OK;
}

enum status parse_bunary(BParser *p, int depth, Node **out) {
    Node *child = NULL;
    Node *n;
    char name[2];
    char c;
    enum status st;
    if (depth > MAX_DEPTH) {
        return ERR_DEPTH;
    }
    b_skip(p);
    c = p->s[p->pos];
    if (c == '~') {
        p->pos++;
        st = parse_bunary(p, depth + 1, &child);
        if (st != OK) {
            return st;
        }
        n = make_node(T_UN, B_NOT, 0, NULL, child, NULL);
        if (n == NULL) {
            return ERR_MEMORY;
        }
        *out = n;
        return OK;
    }
    if (c == '(') {
        p->pos++;
        st = parse_blevel(p, 1, depth + 1, &child);
        if (st != OK) {
            return st;
        }
        b_skip(p);
        if (p->s[p->pos] != ')') {
            tree_free(child);
            return ERR_SYNTAX;
        }
        p->pos++;
        *out = child;
        return OK;
    }
    if (c == '0' || c == '1') {
        n = make_node(T_NUM, 0, c - '0', NULL, NULL, NULL);
    } else if (is_letter(c)) {
        name[0] = c;
        name[1] = '\0';
        p->present[(unsigned char)c] = 1;
        n = make_node(T_VAR, 0, 0, name, NULL, NULL);
    } else {
        return ERR_SYNTAX;
    }
    if (n == NULL) {
        return ERR_MEMORY;
    }
    p->pos++;
    *out = n;
    return OK;
}

enum status build_btree(const char *s, Node **root, char *vars, int *nv) {
    BParser p;
    Node *r = NULL;
    int count = 0;
    int c;
    enum status st;
    if (s == NULL || root == NULL || vars == NULL || nv == NULL) {
        return ERR_NULL;
    }
    memset(&p, 0, sizeof(p));
    p.s = s;
    st = parse_blevel(&p, 1, 0, &r);
    if (st != OK) {
        return st;
    }
    b_skip(&p);
    if (s[p.pos] != '\0') {
        tree_free(r);
        return ERR_SYNTAX;
    }
    for (c = 0; c < 256; c++) {
        if (p.present[c]) {
            if (count >= MAX_TABLE_VARS) {
                tree_free(r);
                return ERR_TOO_MANY_VARS;
            }
            vars[count] = (char)c;
            count++;
        }
    }
    *root = r;
    *nv = count;
    return OK;
}

int bool_eval(const Node *t, const int *vals) {
    int a;
    int b;
    if (t->type == T_NUM) {
        return (int)t->value;
    }
    if (t->type == T_VAR) {
        return vals[(unsigned char)t->name[0]];
    }
    a = bool_eval(t->left, vals);
    if (t->type == T_UN) {
        return !a;
    }
    b = bool_eval(t->right, vals);
    switch (t->op) {
    case B_AND:
        return a && b;
    case B_OR:
        return a || b;
    case B_IMPL:
        return !a || b;
    case B_COIMPL:
        return a && !b;
    case B_XOR:
        return a != b;
    case B_EQV:
        return a == b;
    case B_SHEFFER:
        return !(a && b);
    default:
        return !(a || b);
    }
}

enum status read_line(FILE *f, char *buf, size_t size, int *too_long) {
    size_t len;
    int c;
    if (f == NULL || buf == NULL || too_long == NULL || size < 2) {
        return ERR_NULL;
    }
    *too_long = 0;
    if (fgets(buf, (int)size, f) == NULL) {
        return ferror(f) ? ERR_READ : ERR_EOF;
    }
    len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
        len--;
    } else if (len == size - 1) {
        *too_long = 1;
        c = fgetc(f);
        while (c != '\n' && c != EOF) {
            c = fgetc(f);
        }
    }
    while (len > 0 && buf[len - 1] == '\r') {
        buf[len - 1] = '\0';
        len--;
    }
    return OK;
}

enum status parse_ll(const char *s, long long *out) {
    unsigned long long v = 0;
    unsigned long long limit;
    size_t i = 0;
    int neg = 0;
    int d;
    while (s[i] == ' ' || s[i] == '\t') {
        i++;
    }
    if (s[i] == '-') {
        neg = 1;
        i++;
    } else if (s[i] == '+') {
        i++;
    }
    if (!is_digit(s[i])) {
        return ERR_NUMBER;
    }
    limit = (unsigned long long)LLONG_MAX + (neg ? 1 : 0);
    while (is_digit(s[i])) {
        d = s[i] - '0';
        if (v > (limit - (unsigned long long)d) / 10) {
            return ERR_NUMBER;
        }
        v = v * 10 + (unsigned long long)d;
        i++;
    }
    while (s[i] == ' ' || s[i] == '\t') {
        i++;
    }
    if (s[i] != '\0') {
        return ERR_NUMBER;
    }
    if (neg) {
        *out = (v > (unsigned long long)LLONG_MAX) ? LLONG_MIN : -(long long)v;
    } else {
        *out = (long long)v;
    }
    return OK;
}

enum status ask_values(VarTable *vars, const Item *items, size_t count) {
    char line[LINE_LEN];
    long long v = 0;
    int too_long;
    size_t i;
    enum status st;
    for (i = 0; i < count; i++) {
        if (items[i].type != T_VAR || vars_find(vars, items[i].name, &v)) {
            continue;
        }
        while (1) {
            printf("      value of %s: ", items[i].name);
            fflush(stdout);
            st = read_line(stdin, line, sizeof(line), &too_long);
            if (st != OK) {
                printf("\n");
                return ERR_NO_VALUE;
            }
            if (!too_long && parse_ll(line, &v) == OK) {
                break;
            }
            printf("      not an integer, try again\n");
        }
        st = vars_add(vars, items[i].name, v);
        if (st != OK) {
            return st;
        }
    }
    return OK;
}

const char *op_mnemonic(int op) {
    switch (op) {
    case '+':
        return "add";
    case '-':
        return "sub";
    case '*':
        return "mul";
    case '/':
        return "div";
    case '%':
        return "mod";
    case '^':
        return "pow";
    default:
        return "neg";
    }
}

enum status write_tree(FILE *f, const Node *t, int depth) {
    int i;
    int r;
    enum status st;
    if (t == NULL) {
        return OK;
    }
    for (i = 0; i < depth; i++) {
        if (fputs("    ", f) == EOF) {
            return ERR_WRITE;
        }
    }
    if (t->type == T_NUM) {
        r = fprintf(f, "%lld\n", t->value);
    } else if (t->type == T_VAR) {
        r = fprintf(f, "%s\n", t->name);
    } else if (t->type == T_UN) {
        r = fputs("neg\n", f);
    } else {
        r = fprintf(f, "%c\n", (char)t->op);
    }
    if (r < 0) {
        return ERR_WRITE;
    }
    st = write_tree(f, t->left, depth + 1);
    if (st != OK) {
        return st;
    }
    return write_tree(f, t->right, depth + 1);
}

enum status write_instruction_file(const char *path, const char *expr, const Compiled *c) {
    FILE *f;
    const Item *it;
    size_t i;
    int r;
    enum status st = OK;
    f = fopen(path, "w");
    if (f == NULL) {
        return ERR_OPEN;
    }
    if (fprintf(f, "Expression: %s\nTree:\n", expr) < 0) {
        st = ERR_WRITE;
    }
    if (st == OK) {
        st = write_tree(f, c->root, 0);
    }
    if (st == OK && fputs("RPN:", f) == EOF) {
        st = ERR_WRITE;
    }
    for (i = 0; i < c->count && st == OK; i++) {
        it = &c->rpn[i];
        if (it->type == T_NUM) {
            r = fprintf(f, " %lld", it->value);
        } else if (it->type == T_VAR) {
            r = fprintf(f, " %s", it->name);
        } else if (it->type == T_UN) {
            r = fputs(" neg", f);
        } else {
            r = fprintf(f, " %c", (char)it->op);
        }
        if (r < 0) {
            st = ERR_WRITE;
        }
    }
    if (st == OK && fputs("\nInstructions:\n", f) == EOF) {
        st = ERR_WRITE;
    }
    for (i = 0; i < c->count && st == OK; i++) {
        it = &c->rpn[i];
        if (it->type == T_NUM) {
            r = fprintf(f, "push %lld\n", it->value);
        } else if (it->type == T_VAR) {
            r = fprintf(f, "load %s\n", it->name);
        } else if (it->type == T_UN) {
            r = fputs("neg\n", f);
        } else {
            r = fprintf(f, "%s\n", op_mnemonic(it->op));
        }
        if (r < 0) {
            st = ERR_WRITE;
        }
    }
    if (fclose(f) != 0 && st == OK) {
        st = ERR_WRITE;
    }
    return st;
}

enum status make_path(char *out, size_t size, const char *base, const char *suffix) {
    int w = snprintf(out, size, "%s%s", base, suffix);
    if (w < 0 || (size_t)w >= size) {
        return ERR_PATH;
    }
    return OK;
}

enum status make_instr_path(char *out, size_t size, const char *base, int index) {
    int w = snprintf(out, size, "%s.%d.instr.txt", base, index);
    if (w < 0 || (size_t)w >= size) {
        return ERR_PATH;
    }
    return OK;
}

enum status report_add(Report *r, int index, const char *expr, enum status why) {
    if (r->f == NULL) {
        r->f = fopen(r->path, "w");
        if (r->f == NULL) {
            return ERR_OPEN;
        }
    }
    if (fprintf(r->f, "Expression index: %d\nExpression: %s\nReason: %s\n\n",
                index, expr, error_text(why)) < 0) {
        return ERR_WRITE;
    }
    r->count++;
    return OK;
}

enum status report_close(Report *r) {
    enum status st = OK;
    if (r->f != NULL) {
        if (fclose(r->f) != 0) {
            st = ERR_WRITE;
        }
        r->f = NULL;
    }
    return st;
}

enum status calc_one(const char *path, int index, const char *expr, int too_long,
                     VarTable *vars, enum status *why) {
    Compiled c;
    char instr_path[PATH_LEN];
    long long value = 0;
    enum status st;
    *why = OK;
    if (too_long) {
        *why = ERR_LINE_LEN;
        return OK;
    }
    st = compile_expression(expr, &c);
    if (st == ERR_MEMORY) {
        return st;
    }
    if (st != OK) {
        *why = st;
        return OK;
    }
    st = make_instr_path(instr_path, sizeof(instr_path), path, index);
    if (st == OK) {
        st = write_instruction_file(instr_path, expr, &c);
    }
    if (st != OK) {
        compiled_free(&c);
        return st;
    }
    printf("      instructions: %s\n", instr_path);
    st = ask_values(vars, c.rpn, c.count);
    if (st == OK) {
        st = eval_rpn(c.rpn, c.count, vars, &value);
    }
    compiled_free(&c);
    if (st == ERR_MEMORY) {
        return st;
    }
    if (st != OK) {
        *why = st;
        return OK;
    }
    printf("      value: %lld\n", value);
    return OK;
}

enum status process_calc_file(const char *path, VarTable *vars) {
    FILE *f;
    char line[LINE_LEN];
    Report rep;
    int too_long;
    int index = -1;
    enum status st;
    enum status why;
    enum status close_st;
    f = fopen(path, "r");
    if (f == NULL) {
        return ERR_OPEN;
    }
    rep.f = NULL;
    rep.count = 0;
    st = make_path(rep.path, sizeof(rep.path), path, ".errors.txt");
    if (st != OK) {
        fclose(f);
        return st;
    }
    printf("File: %s\n", path);
    while (st == OK) {
        st = read_line(f, line, sizeof(line), &too_long);
        if (st != OK) {
            break;
        }
        index++;
        if (is_blank(line)) {
            continue;
        }
        printf("  [%d] %s\n", index, line);
        st = calc_one(path, index, line, too_long, vars, &why);
        if (st != OK) {
            break;
        }
        if (why != OK) {
            printf("      error: %s\n", error_text(why));
            st = report_add(&rep, index, line, why);
        }
    }
    if (st == ERR_EOF) {
        st = OK;
    }
    fclose(f);
    close_st = report_close(&rep);
    if (st == OK) {
        st = close_st;
    }
    if (st == OK && rep.count > 0) {
        printf("  errors written to: %s\n", rep.path);
    }
    return st;
}

enum status random_path(const char *input, char *out, size_t size) {
    const char *alphabet = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    size_t dir = 0;
    size_t i;
    int tries;
    FILE *probe;
    for (i = 0; input[i] != '\0'; i++) {
        if (input[i] == '/' || input[i] == '\\') {
            dir = i + 1;
        }
    }
    if (dir + RANDOM_NAME_LEN + 5 > size) {
        return ERR_PATH;
    }
    for (tries = 0; tries < NAME_TRIES; tries++) {
        memcpy(out, input, dir);
        for (i = 0; i < RANDOM_NAME_LEN; i++) {
            out[dir + i] = alphabet[rand() % 62];
        }
        strcpy(out + dir + RANDOM_NAME_LEN, ".txt");
        probe = fopen(out, "r");
        if (probe == NULL) {
            return OK;
        }
        fclose(probe);
    }
    return ERR_OPEN;
}

enum status write_table(FILE *f, const char *expr, int index, const Node *root,
                        const char *vars, int nv) {
    int vals[256];
    long rows;
    long r;
    int i;
    if (fprintf(f, "Expression %d: %s\n", index, expr) < 0) {
        return ERR_WRITE;
    }
    for (i = 0; i < nv; i++) {
        if (fprintf(f, "%c ", vars[i]) < 0) {
            return ERR_WRITE;
        }
    }
    if (fputs(nv > 0 ? "| F\n" : "F\n", f) == EOF) {
        return ERR_WRITE;
    }
    memset(vals, 0, sizeof(vals));
    rows = 1L << nv;
    for (r = 0; r < rows; r++) {
        for (i = 0; i < nv; i++) {
            vals[(unsigned char)vars[i]] = (int)((r >> (nv - 1 - i)) & 1);
            if (fprintf(f, "%d ", vals[(unsigned char)vars[i]]) < 0) {
                return ERR_WRITE;
            }
        }
        if (fprintf(f, "%s%d\n", nv > 0 ? "| " : "", bool_eval(root, vals)) < 0) {
            return ERR_WRITE;
        }
    }
    if (fputs("\n", f) == EOF) {
        return ERR_WRITE;
    }
    return OK;
}

enum status process_table_file(const char *path) {
    FILE *in;
    FILE *out;
    char line[LINE_LEN];
    char out_path[PATH_LEN];
    char vars[MAX_TABLE_VARS];
    Node *root;
    int nv;
    int too_long;
    int index = -1;
    enum status st;
    enum status why;
    in = fopen(path, "r");
    if (in == NULL) {
        return ERR_OPEN;
    }
    st = random_path(path, out_path, sizeof(out_path));
    if (st != OK) {
        fclose(in);
        return st;
    }
    out = fopen(out_path, "w");
    if (out == NULL) {
        fclose(in);
        return ERR_OPEN;
    }
    printf("File: %s\n", path);
    while (st == OK) {
        st = read_line(in, line, sizeof(line), &too_long);
        if (st != OK) {
            break;
        }
        index++;
        if (is_blank(line)) {
            continue;
        }
        printf("  [%d] %s\n", index, line);
        root = NULL;
        nv = 0;
        why = too_long ? ERR_LINE_LEN : build_btree(line, &root, vars, &nv);
        if (why == ERR_MEMORY) {
            st = why;
            break;
        }
        if (why != OK) {
            printf("      error: %s\n", error_text(why));
            if (fprintf(out, "Expression %d: %s\nError: %s\n\n", index, line, error_text(why)) < 0) {
                st = ERR_WRITE;
            }
            continue;
        }
        st = write_table(out, line, index, root, vars, nv);
        tree_free(root);
    }
    if (st == ERR_EOF) {
        st = OK;
    }
    fclose(in);
    if (fclose(out) != 0 && st == OK) {
        st = ERR_WRITE;
    }
    if (st == OK) {
        printf("  truth tables written to: %s\n", out_path);
    }
    return st;
}

void print_usage(const char *prog) {
    printf("Error: %s\n", error_text(ERR_ARGS));
    printf("Usage: %s file1 [file2 ...] --calculate | --table\n", prog);
}

int main(int argc, char *argv[]) {
    VarTable vars = {NULL, 0, 0};
    int mode = M_NONE;
    int files = 0;
    int code = 0;
    int i;
    enum status st;
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--table") == 0 || strcmp(argv[i], "--calculate") == 0) {
            if (mode != M_NONE) {
                print_usage(argv[0]);
                return 1;
            }
            mode = (strcmp(argv[i], "--table") == 0) ? M_TABLE : M_CALC;
        } else if (argv[i][0] == '-' && argv[i][1] == '-') {
            print_usage(argv[0]);
            return 1;
        } else {
            files++;
        }
    }
    if (mode == M_NONE || files == 0) {
        print_usage(argv[0]);
        return 1;
    }
    srand((unsigned)time(NULL));
    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '-' && argv[i][1] == '-') {
            continue;
        }
        if (mode == M_CALC) {
            st = process_calc_file(argv[i], &vars);
        } else {
            st = process_table_file(argv[i]);
        }
        if (st != OK) {
            printf("%s: error: %s\n", argv[i], error_text(st));
            code = 1;
            if (st == ERR_MEMORY) {
                break;
            }
        }
    }
    vars_free(&vars);
    return code;
}