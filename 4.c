#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define VARS 26
#define TOKEN_LEN 128
#define TEXT_LEN 160
#define NUMBER_LEN 40

enum status {
    OK,
    ERR_NULL,
    ERR_ARGS,
    ERR_OPEN,
    ERR_READ,
    ERR_WRITE,
    ERR_COMMENT,
    ERR_SYNTAX,
    ERR_UNKNOWN,
    ERR_END,
    ERR_UNDEFINED,
    ERR_BASE,
    ERR_NUMBER,
    ERR_OVERFLOW,
    ERR_EOF,
    ERR_MEMORY
};

enum kind { K_BINARY, K_NOT, K_READ, K_WRITE };

enum op {
    OP_OR,
    OP_AND,
    OP_IMPL,
    OP_CONV,
    OP_EQV,
    OP_XOR,
    OP_COIMPL,
    OP_SHEFFER,
    OP_PEIRCE
};

typedef struct {
    int kind;
    int op;
    int target;
    int a;
    int b;
    int base;
} Instr;

typedef struct {
    uint32_t value[VARS];
    int defined[VARS];
} State;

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
        return "can not read input";
    case ERR_WRITE:
        return "can not write output";
    case ERR_COMMENT:
        return "bad comment (not closed or unexpected '}')";
    case ERR_SYNTAX:
        return "wrong instruction syntax";
    case ERR_UNKNOWN:
        return "unknown instruction";
    case ERR_END:
        return "instruction is not finished with ';'";
    case ERR_UNDEFINED:
        return "variable is not initialized";
    case ERR_BASE:
        return "base must be in range 2..36";
    case ERR_NUMBER:
        return "input is not a valid number in this base";
    case ERR_OVERFLOW:
        return "number does not fit into 32 bits";
    case ERR_EOF:
        return "end of input";
    case ERR_MEMORY:
        return "no memory";
    default:
        return "unknown error";
    }
}

const char *error_kind(enum status st) {
    switch (st) {
    case ERR_SYNTAX:
    case ERR_UNKNOWN:
    case ERR_END:
    case ERR_COMMENT:
        return "syntax";
    case ERR_UNDEFINED:
    case ERR_BASE:
        return "semantic";
    default:
        return "runtime";
    }
}

int ieq(const char *a, const char *b) {
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return 0;
        }
        a++;
        b++;
    }
    return *a == *b;
}

char *trim(char *s) {
    size_t n;
    while (*s == ' ') {
        s++;
    }
    n = strlen(s);
    while (n > 0 && s[n - 1] == ' ') {
        s[n - 1] = '\0';
        n--;
    }
    return s;
}

void skip_ws(const char *s, size_t *pos) {
    while (isspace((unsigned char)s[*pos])) {
        (*pos)++;
    }
}

int digit_value(int c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'z') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'Z') {
        return c - 'A' + 10;
    }
    return -1;
}

uint32_t apply_op(int op, uint32_t a, uint32_t b) {
    switch (op) {
    case OP_OR:
        return (uint32_t)(a | b);
    case OP_AND:
        return (uint32_t)(a & b);
    case OP_IMPL:
        return (uint32_t)(~a | b);
    case OP_CONV:
        return (uint32_t)(a | ~b);
    case OP_EQV:
        return (uint32_t)~(a ^ b);
    case OP_XOR:
        return (uint32_t)(a ^ b);
    case OP_COIMPL:
        return (uint32_t)(a & ~b);
    case OP_SHEFFER:
        return (uint32_t)~(a & b);
    default:
        return (uint32_t)~(a | b);
    }
}

enum status parse_number(const char *s, int base, uint32_t *out) {
    unsigned long long v = 0;
    size_t i;
    int d;
    if (s == NULL || out == NULL) {
        return ERR_NULL;
    }
    if (base < 2 || base > 36) {
        return ERR_BASE;
    }
    if (s[0] == '\0') {
        return ERR_NUMBER;
    }
    for (i = 0; s[i] != '\0'; i++) {
        d = digit_value((unsigned char)s[i]);
        if (d < 0 || d >= base) {
            return ERR_NUMBER;
        }
        v = v * (unsigned long long)base + (unsigned long long)d;
        if (v > UINT32_MAX) {
            return ERR_OVERFLOW;
        }
    }
    *out = (uint32_t)v;
    return OK;
}

enum status format_number(uint32_t v, int base, char *buf, size_t size) {
    const char *digits = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    char tmp[33];
    size_t n = 0;
    size_t i;
    if (buf == NULL) {
        return ERR_NULL;
    }
    if (base < 2 || base > 36) {
        return ERR_BASE;
    }
    if (size < 34) {
        return ERR_ARGS;
    }
    if (v == 0) {
        tmp[n] = '0';
        n++;
    }
    while (v != 0) {
        tmp[n] = digits[v % (uint32_t)base];
        n++;
        v = v / (uint32_t)base;
    }
    for (i = 0; i < n; i++) {
        buf[i] = tmp[n - 1 - i];
    }
    buf[n] = '\0';
    return OK;
}

enum status read_var(const char *s, size_t *pos, int *index) {
    if (!isalpha((unsigned char)s[*pos]) || isalpha((unsigned char)s[*pos + 1])) {
        return ERR_SYNTAX;
    }
    *index = toupper((unsigned char)s[*pos]) - 'A';
    (*pos)++;
    return OK;
}

enum status read_op(const char *s, size_t *pos, int *op) {
    const char *p = s + *pos;
    size_t len = 1;
    if (strncmp(p, "->", 2) == 0) {
        *op = OP_IMPL;
        len = 2;
    } else if (strncmp(p, "<-", 2) == 0) {
        *op = OP_CONV;
        len = 2;
    } else if (strncmp(p, "<>", 2) == 0) {
        *op = OP_XOR;
        len = 2;
    } else if (strncmp(p, "+>", 2) == 0) {
        *op = OP_COIMPL;
        len = 2;
    } else if (p[0] == '+') {
        *op = OP_OR;
    } else if (p[0] == '&') {
        *op = OP_AND;
    } else if (p[0] == '~') {
        *op = OP_EQV;
    } else if (p[0] == '?') {
        *op = OP_SHEFFER;
    } else if (p[0] == '!') {
        *op = OP_PEIRCE;
    } else {
        return ERR_SYNTAX;
    }
    *pos += len;
    return OK;
}

enum status parse_assign(const char *s, size_t *pos, Instr *in) {
    enum status st;
    skip_ws(s, pos);
    if (s[*pos] != ':' || s[*pos + 1] != '=') {
        return ERR_SYNTAX;
    }
    *pos += 2;
    skip_ws(s, pos);
    if (s[*pos] == '\\') {
        (*pos)++;
        skip_ws(s, pos);
        st = read_var(s, pos, &in->a);
        if (st != OK) {
            return st;
        }
        in->kind = K_NOT;
    } else {
        st = read_var(s, pos, &in->a);
        if (st != OK) {
            return st;
        }
        skip_ws(s, pos);
        st = read_op(s, pos, &in->op);
        if (st != OK) {
            return st;
        }
        skip_ws(s, pos);
        st = read_var(s, pos, &in->b);
        if (st != OK) {
            return st;
        }
        in->kind = K_BINARY;
    }
    skip_ws(s, pos);
    if (s[*pos] != '\0') {
        return ERR_SYNTAX;
    }
    return OK;
}

enum status parse_io(const char *s, size_t *pos, Instr *in) {
    long v = 0;
    int digits = 0;
    enum status st;
    skip_ws(s, pos);
    if (s[*pos] != '(') {
        return ERR_SYNTAX;
    }
    (*pos)++;
    skip_ws(s, pos);
    st = read_var(s, pos, &in->target);
    if (st != OK) {
        return st;
    }
    skip_ws(s, pos);
    if (s[*pos] != ',') {
        return ERR_SYNTAX;
    }
    (*pos)++;
    skip_ws(s, pos);
    while (isdigit((unsigned char)s[*pos])) {
        if (v <= 1000) {
            v = v * 10 + (s[*pos] - '0');
        }
        digits++;
        (*pos)++;
    }
    if (digits == 0) {
        return ERR_SYNTAX;
    }
    skip_ws(s, pos);
    if (s[*pos] != ')') {
        return ERR_SYNTAX;
    }
    (*pos)++;
    skip_ws(s, pos);
    if (s[*pos] != '\0') {
        return ERR_SYNTAX;
    }
    in->base = (int)v;
    return OK;
}

enum status parse_instr(const char *s, Instr *in) {
    char word[8];
    size_t pos = 0;
    size_t n = 0;
    if (s == NULL || in == NULL) {
        return ERR_NULL;
    }
    memset(in, 0, sizeof(*in));
    skip_ws(s, &pos);
    while (isalpha((unsigned char)s[pos])) {
        if (n < 7) {
            word[n] = s[pos];
        }
        n++;
        pos++;
    }
    if (n == 0) {
        return ERR_SYNTAX;
    }
    if (n > 7) {
        return ERR_UNKNOWN;
    }
    word[n] = '\0';
    if (n == 1) {
        in->target = toupper((unsigned char)word[0]) - 'A';
        return parse_assign(s, &pos, in);
    }
    if (ieq(word, "read")) {
        in->kind = K_READ;
        return parse_io(s, &pos, in);
    }
    if (ieq(word, "write")) {
        in->kind = K_WRITE;
        return parse_io(s, &pos, in);
    }
    return ERR_UNKNOWN;
}

enum status check_instr(const State *s, const Instr *in) {
    if (in->kind == K_BINARY) {
        if (!s->defined[in->a] || !s->defined[in->b]) {
            return ERR_UNDEFINED;
        }
    } else if (in->kind == K_NOT) {
        if (!s->defined[in->a]) {
            return ERR_UNDEFINED;
        }
    } else {
        if (in->base < 2 || in->base > 36) {
            return ERR_BASE;
        }
        if (in->kind == K_WRITE && !s->defined[in->target]) {
            return ERR_UNDEFINED;
        }
    }
    return OK;
}

enum status execute(State *s, const Instr *in, const char *token,
                    char *result, size_t size) {
    uint32_t v = 0;
    enum status st;
    switch (in->kind) {
    case K_BINARY:
        v = apply_op(in->op, s->value[in->a], s->value[in->b]);
        break;
    case K_NOT:
        v = (uint32_t)~s->value[in->a];
        break;
    case K_READ:
        st = parse_number(token, in->base, &v);
        if (st != OK) {
            return st;
        }
        break;
    default:
        return format_number(s->value[in->target], in->base, result, size);
    }
    s->value[in->target] = v;
    s->defined[in->target] = 1;
    return OK;
}

int involved(const Instr *in, int *idx) {
    int cand[3];
    int c = 0;
    int n = 0;
    int i;
    int k;
    int dup;
    cand[c] = in->target;
    c++;
    if (in->kind == K_BINARY) {
        cand[c] = in->a;
        c++;
        cand[c] = in->b;
        c++;
    } else if (in->kind == K_NOT) {
        cand[c] = in->a;
        c++;
    }
    for (i = 0; i < c; i++) {
        dup = 0;
        for (k = 0; k < n; k++) {
            if (idx[k] == cand[i]) {
                dup = 1;
            }
        }
        if (!dup) {
            idx[n] = cand[i];
            n++;
        }
    }
    return n;
}

void format_vars(const State *s, const Instr *in, char *buf, size_t size) {
    int idx[3];
    int n = involved(in, idx);
    size_t pos = 0;
    int w;
    int i;
    buf[0] = '\0';
    for (i = 0; i < n; i++) {
        if (s->defined[idx[i]]) {
            w = snprintf(buf + pos, size - pos, "%s%c=0x%08lX",
                         i > 0 ? ", " : "", 'A' + idx[i],
                         (unsigned long)s->value[idx[i]]);
        } else {
            w = snprintf(buf + pos, size - pos, "%s%c=undefined",
                         i > 0 ? ", " : "", 'A' + idx[i]);
        }
        if (w < 0 || (size_t)w >= size - pos) {
            return;
        }
        pos += (size_t)w;
    }
}

enum status log_success(FILE *trace, int number, const char *text,
                        const char *before, const char *after) {
    if (fprintf(trace, "[%d] %s\n    before: %s\n    after:  %s\n",
                number, text, before, after) < 0) {
        return ERR_WRITE;
    }
    return OK;
}

enum status log_failure(FILE *trace, int number, const char *text,
                        enum status st, const char *before) {
    if (fprintf(trace, "[%d] %s\n", number, text) < 0) {
        return ERR_WRITE;
    }
    if (before != NULL && fprintf(trace, "    before: %s\n", before) < 0) {
        return ERR_WRITE;
    }
    if (fprintf(trace, "    error (%s): %s\n", error_kind(st), error_text(st)) < 0) {
        return ERR_WRITE;
    }
    return OK;
}

enum status read_token(FILE *in, char *buf, size_t size) {
    size_t n = 0;
    int toolong = 0;
    int c;
    if (in == NULL || buf == NULL || size < 2) {
        return ERR_NULL;
    }
    c = fgetc(in);
    while (c != EOF && isspace(c)) {
        c = fgetc(in);
    }
    if (c == EOF) {
        return ferror(in) ? ERR_READ : ERR_EOF;
    }
    while (c != EOF && !isspace(c)) {
        if (n < size - 1) {
            buf[n] = (char)c;
            n++;
        } else {
            toolong = 1;
        }
        c = fgetc(in);
    }
    buf[n] = '\0';
    return toolong ? ERR_OVERFLOW : OK;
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

void add_space(char *res, size_t *n) {
    if (*n > 0 && res[*n - 1] != ' ') {
        res[*n] = ' ';
        (*n)++;
    }
}

enum status strip_comments(const char *in, size_t size, char **out) {
    char *res;
    size_t i;
    size_t n = 0;
    int depth = 0;
    int line = 0;
    char c;
    res = (char *)malloc(size + 1);
    if (res == NULL) {
        return ERR_MEMORY;
    }
    for (i = 0; i < size; i++) {
        c = in[i];
        if (line) {
            if (c == '\n') {
                line = 0;
            }
        } else if (depth > 0) {
            if (c == '{') {
                depth++;
            } else if (c == '}') {
                depth--;
            }
        } else if (c == '%') {
            add_space(res, &n);
            line = 1;
        } else if (c == '{') {
            add_space(res, &n);
            depth = 1;
        } else if (c == '}') {
            free(res);
            return ERR_COMMENT;
        } else if (isspace((unsigned char)c)) {
            add_space(res, &n);
        } else {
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

enum status process(State *s, const char *text, int number, FILE *trace, FILE *in) {
    Instr instr;
    char before[TEXT_LEN];
    char after[TEXT_LEN];
    char token[TOKEN_LEN];
    char result[NUMBER_LEN];
    int have_before = 0;
    enum status st;
    token[0] = '\0';
    result[0] = '\0';
    before[0] = '\0';
    st = parse_instr(text, &instr);
    if (st == OK) {
        format_vars(s, &instr, before, sizeof(before));
        have_before = 1;
        st = check_instr(s, &instr);
    }
    if (st == OK && instr.kind == K_READ) {
        printf("Enter %c (base %d): ", 'A' + instr.target, instr.base);
        fflush(stdout);
        st = read_token(in, token, sizeof(token));
    }
    if (st == OK) {
        st = execute(s, &instr, token, result, sizeof(result));
    }
    if (st != OK) {
        return log_failure(trace, number, text, st, have_before ? before : NULL);
    }
    format_vars(s, &instr, after, sizeof(after));
    st = log_success(trace, number, text, before, after);
    if (st != OK) {
        return st;
    }
    if (instr.kind == K_WRITE) {
        printf("%c = %s (base %d)\n", 'A' + instr.target, result, instr.base);
    }
    return OK;
}

void report_fatal(FILE *trace, const char *name, enum status st) {
    printf("%s: error: %s\n", name, error_text(st));
    if (trace != stdout) {
        fprintf(trace, "%s: error (%s): %s\n", name, error_kind(st), error_text(st));
    }
}

int run(const char *program, FILE *trace) {
    State state;
    char *raw = NULL;
    char *text = NULL;
    char *pos;
    char *semi;
    char *stmt;
    size_t size = 0;
    int number = 0;
    int code = 0;
    enum status st;
    st = read_file(program, &raw, &size);
    if (st != OK) {
        report_fatal(trace, program, st);
        return 1;
    }
    st = strip_comments(raw, size, &text);
    free(raw);
    if (st != OK) {
        report_fatal(trace, program, st);
        return 1;
    }
    memset(&state, 0, sizeof(state));
    pos = text;
    while (*pos != '\0') {
        semi = strchr(pos, ';');
        if (semi == NULL) {
            stmt = trim(pos);
            if (stmt[0] != '\0') {
                number++;
                st = log_failure(trace, number, stmt, ERR_END, NULL);
                if (st != OK) {
                    printf("Error: %s\n", error_text(st));
                    code = 1;
                }
            }
            break;
        }
        *semi = '\0';
        stmt = trim(pos);
        if (stmt[0] != '\0') {
            number++;
            st = process(&state, stmt, number, trace, stdin);
            if (st != OK) {
                printf("Error: %s\n", error_text(st));
                code = 1;
                break;
            }
        }
        pos = semi + 1;
    }

    free(text);
    return code;
}

void print_usage(const char *prog) {
    printf("Error: %s\n", error_text(ERR_ARGS));
    printf("Usage: %s program_file [/trace trace_file]\n", prog);
}

int main(int argc, char *argv[])
{
    const char *program = NULL;
    const char *trace_path = NULL;
    FILE *trace = stdout;
    int code;
    int i;
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "/trace") == 0) {
            if (trace_path != NULL || i + 1 >= argc) {
                print_usage(argv[0]);
                return 1;
            }
            trace_path = argv[i + 1];
            i++;
        } else if (program == NULL) {
            program = argv[i];
        } else {
            print_usage(argv[0]);
            return 1;
        }
    }
    if (program == NULL) {
        print_usage(argv[0]);
        return 1;
    }
    if (trace_path != NULL && strcmp(trace_path, program) == 0) {
        printf("Error: program file and trace file must be different\n");
        return 1;
    }
    if (trace_path != NULL) {
        trace = fopen(trace_path, "w");
        if (trace == NULL) {
            printf("%s: error: %s\n", trace_path, error_text(ERR_OPEN));
            return 1;
        }
    }
    code = run(program, trace);
    if (trace != stdout && fclose(trace) != 0) {
        printf("%s: error: %s\n", trace_path, error_text(ERR_WRITE));
        code = 1;
    }
    return code;
}