#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <limits.h>
#include <ctype.h>
#include <time.h>

#define ARRAYS 26
#define MAX_ARGS 4
#define NAME_LEN 16
#define TOKEN_LEN 64
#define MAX_COUNT 100000000LL

typedef unsigned long long ull;

enum status {
    OK,
    ERR_NULL,
    ERR_ARGS,
    ERR_OPEN,
    ERR_READ,
    ERR_WRITE,
    ERR_SYNTAX,
    ERR_END,
    ERR_UNKNOWN,
    ERR_PARAMS,
    ERR_NAME,
    ERR_NUMBER,
    ERR_RANGE,
    ERR_EMPTY,
    ERR_MEMORY
};

enum command {
    C_LOAD,
    C_SAVE,
    C_RAND,
    C_CONCAT,
    C_FREE,
    C_REMOVE,
    C_COPY,
    C_SORT,
    C_SHUFFLE,
    C_STATS,
    C_PRINT
};

typedef struct {
    long long *data;
    size_t len;
} Array;

typedef struct {
    ull key;
    long long value;
} Item;

typedef struct {
    size_t size;
    long long max;
    size_t max_index;
    long long min;
    size_t min_index;
    long long mode;
    size_t mode_count;
    double mean;
    double max_dev;
} Stats;

const char *error_text(enum status st)
{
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
    case ERR_SYNTAX:
        return "wrong instruction syntax";
    case ERR_END:
        return "instruction is not finished with ';'";
    case ERR_UNKNOWN:
        return "unknown instruction";
    case ERR_PARAMS:
        return "wrong number of parameters";
    case ERR_NAME:
        return "array name must be one letter A-Z";
    case ERR_NUMBER:
        return "wrong number";
    case ERR_RANGE:
        return "index or value is out of range";
    case ERR_EMPTY:
        return "array is empty";
    case ERR_MEMORY:
        return "no memory";
    default:
        return "unknown error";
    }
}

int is_blank(const char *s)
{
    while (*s != '\0') {
        if (!isspace((unsigned char)*s)) {
            return 0;
        }
        s++;
    }
    return 1;
}

char *trim(char *s)
{
    size_t n;

    while (*s != '\0' && isspace((unsigned char)*s)) {
        s++;
    }
    n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) {
        s[n - 1] = '\0';
        n--;
    }
    return s;
}

int ieq(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return 0;
        }
        a++;
        b++;
    }
    return *a == *b;
}

double dabs(double x)
{
    return x < 0.0 ? -x : x;
}

ull rand64(void)
{
    ull r = 0;
    int i;

    for (i = 0; i < 5; i++) {
        r = (r << 15) ^ (ull)(rand() & 0x7FFF);
    }
    return r;
}

long long *new_values(size_t n)
{
    if (n > SIZE_MAX / sizeof(long long)) {
        return NULL;
    }
    return (long long *)malloc((n == 0 ? 1 : n) * sizeof(long long));
}

void array_set(Array *a, long long *data, size_t len)
{
    free(a->data);
    a->data = data;
    a->len = len;
}

enum status parse_ll(const char *s, long long *out)
{
    ull v = 0;
    ull limit;
    int neg = 0;
    int d;
    size_t i = 0;

    if (s == NULL || out == NULL) {
        return ERR_NULL;
    }
    if (s[0] == '-') {
        neg = 1;
        i = 1;
    } else if (s[0] == '+') {
        i = 1;
    }
    if (s[i] == '\0') {
        return ERR_NUMBER;
    }
    limit = (ull)LLONG_MAX + (ull)neg;
    for (; s[i] != '\0'; i++) {
        if (s[i] < '0' || s[i] > '9') {
            return ERR_NUMBER;
        }
        d = s[i] - '0';
        if (v > (limit - (ull)d) / 10) {
            return ERR_NUMBER;
        }
        v = v * 10 + (ull)d;
    }
    if (neg) {
        *out = (v > (ull)LLONG_MAX) ? LLONG_MIN : -(long long)v;
    } else {
        *out = (long long)v;
    }
    return OK;
}

enum status parse_name(const char *s, int *index)
{
    if (s == NULL || index == NULL) {
        return ERR_NULL;
    }
    if (s[0] == '\0' || s[1] != '\0') {
        return ERR_NAME;
    }
    if (s[0] >= 'A' && s[0] <= 'Z') {
        *index = s[0] - 'A';
    } else if (s[0] >= 'a' && s[0] <= 'z') {
        *index = s[0] - 'a';
    } else {
        return ERR_NAME;
    }
    return OK;
}

enum status check_range(const Array *a, long long from, long long to)
{
    if (from < 0 || to < from || to >= (long long)a->len) {
        return ERR_RANGE;
    }
    return OK;
}

enum status arr_load(Array *a, const char *path, size_t *skipped)
{
    FILE *f;
    long long *data = NULL;
    long long *tmp;
    long long v;
    char tok[TOKEN_LEN];
    size_t len = 0;
    size_t cap = 0;
    size_t bad = 0;
    size_t n = 0;
    int toolong = 0;
    int c;

    if (a == NULL || path == NULL || skipped == NULL) {
        return ERR_NULL;
    }
    f = fopen(path, "r");
    if (f == NULL) {
        return ERR_OPEN;
    }

    c = fgetc(f);
    while (1) {
        if (c == EOF || isspace((unsigned char)c)) {
            if (n > 0 || toolong) {
                tok[n] = '\0';
                if (toolong || parse_ll(tok, &v) != OK) {
                    bad++;
                } else {
                    if (len == cap) {
                        if (cap > SIZE_MAX / 2 / sizeof(long long)) {
                            free(data);
                            fclose(f);
                            return ERR_MEMORY;
                        }
                        cap = (cap == 0) ? 16 : cap * 2;
                        tmp = (long long *)realloc(data, cap * sizeof(long long));
                        if (tmp == NULL) {
                            free(data);
                            fclose(f);
                            return ERR_MEMORY;
                        }
                        data = tmp;
                    }
                    data[len] = v;
                    len++;
                }
                n = 0;
                toolong = 0;
            }
            if (c == EOF) {
                break;
            }
        } else if (n < TOKEN_LEN - 1) {
            tok[n] = (char)c;
            n++;
        } else {
            toolong = 1;
        }
        c = fgetc(f);
    }

    if (ferror(f)) {
        free(data);
        fclose(f);
        return ERR_READ;
    }
    fclose(f);
    array_set(a, data, len);
    *skipped = bad;
    return OK;
}

enum status arr_save(const Array *a, const char *path)
{
    FILE *f;
    size_t i;
    enum status st = OK;

    if (a == NULL || path == NULL) {
        return ERR_NULL;
    }
    f = fopen(path, "w");
    if (f == NULL) {
        return ERR_OPEN;
    }
    for (i = 0; i < a->len && st == OK; i++) {
        if (fprintf(f, i == 0 ? "%lld" : " %lld", a->data[i]) < 0) {
            st = ERR_WRITE;
        }
    }
    if (st == OK && fprintf(f, "\n") < 0) {
        st = ERR_WRITE;
    }
    if (fclose(f) != 0 && st == OK) {
        st = ERR_WRITE;
    }
    return st;
}

enum status arr_rand(Array *a, long long count, long long lb, long long rb)
{
    long long *data;
    ull span;
    ull r;
    size_t n;
    size_t i;

    if (a == NULL) {
        return ERR_NULL;
    }
    if (count < 0 || count > MAX_COUNT || lb > rb) {
        return ERR_RANGE;
    }
    n = (size_t)count;
    data = new_values(n);
    if (data == NULL) {
        return ERR_MEMORY;
    }
    span = (ull)rb - (ull)lb + 1;
    for (i = 0; i < n; i++) {
        r = rand64();
        if (span != 0) {
            r = r % span;
        }
        data[i] = (long long)((ull)lb + r);
    }
    array_set(a, data, n);
    return OK;
}

enum status arr_concat(Array *a, const Array *b)
{
    long long *data;
    size_t n;

    if (a == NULL || b == NULL) {
        return ERR_NULL;
    }
    n = a->len + b->len;
    data = new_values(n);
    if (data == NULL) {
        return ERR_MEMORY;
    }
    if (a->len > 0) {
        memcpy(data, a->data, a->len * sizeof(long long));
    }
    if (b->len > 0) {
        memcpy(data + a->len, b->data, b->len * sizeof(long long));
    }
    array_set(a, data, n);
    return OK;
}

enum status arr_free(Array *a)
{
    if (a == NULL) {
        return ERR_NULL;
    }
    array_set(a, NULL, 0);
    return OK;
}

enum status arr_remove(Array *a, long long start, long long count)
{
    if (a == NULL) {
        return ERR_NULL;
    }
    if (start < 0 || count < 0 || start > (long long)a->len ||
        count > (long long)a->len - start) {
        return ERR_RANGE;
    }
    memmove(a->data + start, a->data + start + count,
            (a->len - (size_t)start - (size_t)count) * sizeof(long long));
    a->len = a->len - (size_t)count;
    if (a->len == 0) {
        array_set(a, NULL, 0);
    }
    return OK;
}

enum status arr_copy(const Array *src, long long from, long long to, Array *dst)
{
    long long *data;
    size_t n;
    enum status st;

    if (src == NULL || dst == NULL) {
        return ERR_NULL;
    }
    st = check_range(src, from, to);
    if (st != OK) {
        return st;
    }
    n = (size_t)(to - from + 1);
    data = new_values(n);
    if (data == NULL) {
        return ERR_MEMORY;
    }
    memcpy(data, src->data + from, n * sizeof(long long));
    array_set(dst, data, n);
    return OK;
}

int cmp_asc(const void *a, const void *b)
{
    long long x = *(const long long *)a;
    long long y = *(const long long *)b;

    return (x > y) - (x < y);
}

int cmp_desc(const void *a, const void *b)
{
    long long x = *(const long long *)a;
    long long y = *(const long long *)b;

    return (x < y) - (x > y);
}

int cmp_item(const void *a, const void *b)
{
    ull x = ((const Item *)a)->key;
    ull y = ((const Item *)b)->key;

    return (x > y) - (x < y);
}

enum status arr_sort(Array *a, int ascending)
{
    if (a == NULL) {
        return ERR_NULL;
    }
    if (a->len > 1) {
        qsort(a->data, a->len, sizeof(long long), ascending ? cmp_asc : cmp_desc);
    }
    return OK;
}

enum status arr_shuffle(Array *a)
{
    Item *items;
    size_t i;

    if (a == NULL) {
        return ERR_NULL;
    }
    if (a->len < 2) {
        return OK;
    }
    if (a->len > SIZE_MAX / sizeof(Item)) {
        return ERR_MEMORY;
    }
    items = (Item *)malloc(a->len * sizeof(Item));
    if (items == NULL) {
        return ERR_MEMORY;
    }
    for (i = 0; i < a->len; i++) {
        items[i].key = rand64();
        items[i].value = a->data[i];
    }
    qsort(items, a->len, sizeof(Item), cmp_item);
    for (i = 0; i < a->len; i++) {
        a->data[i] = items[i].value;
    }
    free(items);
    return OK;
}

enum status arr_stats(const Array *a, double eps, Stats *s)
{
    long long *copy;
    double sum = 0.0;
    double dev;
    size_t run = 0;
    size_t best = 0;
    size_t i;

    if (a == NULL || s == NULL) {
        return ERR_NULL;
    }
    if (eps < 0.0) {
        return ERR_RANGE;
    }
    if (a->len == 0) {
        return ERR_EMPTY;
    }

    s->size = a->len;
    s->max = a->data[0];
    s->max_index = 0;
    s->min = a->data[0];
    s->min_index = 0;
    for (i = 0; i < a->len; i++) {
        sum += (double)a->data[i];
        if (a->data[i] > s->max) {
            s->max = a->data[i];
            s->max_index = i;
        }
        if (a->data[i] < s->min) {
            s->min = a->data[i];
            s->min_index = i;
        }
    }
    s->mean = sum / (double)a->len;

    s->max_dev = 0.0;
    for (i = 0; i < a->len; i++) {
        dev = dabs((double)a->data[i] - s->mean);
        if (dev > s->max_dev + eps) {
            s->max_dev = dev;
        }
    }

    copy = new_values(a->len);
    if (copy == NULL) {
        return ERR_MEMORY;
    }
    memcpy(copy, a->data, a->len * sizeof(long long));
    qsort(copy, a->len, sizeof(long long), cmp_asc);
    for (i = 0; i < a->len; i++) {
        if (i > 0 && copy[i] == copy[i - 1]) {
            run++;
        } else {
            run = 1;
        }
        if (run >= best) {
            best = run;
            s->mode = copy[i];
        }
    }
    s->mode_count = best;
    free(copy);
    return OK;
}

void print_all(int number, char letter, const Array *a)
{
    size_t i;

    if (a->len == 0) {
        printf("%d. %c is empty\n", number, letter);
        return;
    }
    printf("%d. %c (%zu element(s)):", number, letter, a->len);
    for (i = 0; i < a->len; i++) {
        printf(" %lld", a->data[i]);
    }
    printf("\n");
}

void print_range(int number, char letter, const Array *a, size_t from, size_t to, int range)
{
    size_t i;

    if (!range) {
        printf("%d. %c[%zu] = %lld\n", number, letter, from, a->data[from]);
        return;
    }
    printf("%d. %c[%zu..%zu]:", number, letter, from, to);
    for (i = from; i <= to; i++) {
        printf(" %lld", a->data[i]);
    }
    printf("\n");
}

void print_stats(int number, char letter, const Stats *s)
{
    printf("%d. Stats of %c:\n", number, letter);
    printf("   Size: %zu\n", s->size);
    printf("   Max: %lld (index %zu)\n", s->max, s->max_index);
    printf("   Min: %lld (index %zu)\n", s->min, s->min_index);
    printf("   Most frequent: %lld (%zu time(s))\n", s->mode, s->mode_count);
    printf("   Mean: %.4f\n", s->mean);
    printf("   Max deviation: %.4f\n", s->max_dev);
}

enum status split_instruction(char *text, char *name, char **args, int *count)
{
    char *s = trim(text);
    char *p = s;
    char *rest;
    size_t len;
    size_t i;
    int n = 0;
    int k = 0;

    while ((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z')) {
        if (k >= NAME_LEN - 1) {
            return ERR_UNKNOWN;
        }
        name[k] = *p;
        k++;
        p++;
    }
    name[k] = '\0';
    if (k == 0) {
        return ERR_SYNTAX;
    }
    if (*p != '\0' && *p != '(' && !isspace((unsigned char)*p)) {
        return ERR_SYNTAX;
    }

    rest = trim(p);
    if (rest[0] == '(') {
        len = strlen(rest);
        if (rest[len - 1] != ')') {
            return ERR_SYNTAX;
        }
        rest[len - 1] = '\0';
        rest = trim(rest + 1);
    }

    *count = 0;
    if (rest[0] == '\0') {
        return OK;
    }
    args[0] = rest;
    n = 1;
    len = strlen(rest);
    for (i = 0; i < len; i++) {
        if (rest[i] == ',') {
            if (n == MAX_ARGS) {
                return ERR_PARAMS;
            }
            rest[i] = '\0';
            args[n] = rest + i + 1;
            n++;
        }
    }
    for (i = 0; i < (size_t)n; i++) {
        args[i] = trim(args[i]);
        if (args[i][0] == '\0') {
            return ERR_SYNTAX;
        }
    }
    *count = n;
    return OK;
}

int find_command(const char *name)
{
    const char *names[11] = {"Load", "Save", "Rand", "Concat", "Free", "Remove",
                             "Copy", "Sort", "Shuffle", "Stats", "Print"};
    int i;

    for (i = 0; i < 11; i++) {
        if (ieq(name, names[i])) {
            return i;
        }
    }
    return -1;
}

enum status parse_sort_arg(char *s, int *index, int *ascending)
{
    size_t n = strlen(s);

    if (n < 2) {
        return ERR_SYNTAX;
    }
    if (s[n - 1] == '+') {
        *ascending = 1;
    } else if (s[n - 1] == '-') {
        *ascending = 0;
    } else {
        return ERR_SYNTAX;
    }
    s[n - 1] = '\0';
    return parse_name(trim(s), index);
}

enum status run_instruction(Array *arrays, char *text, int number, double eps)
{
    char name[NAME_LEN];
    char *args[MAX_ARGS];
    char letter;
    Stats stats;
    long long x = 0;
    long long y = 0;
    long long z = 0;
    size_t skipped = 0;
    int n_args = 0;
    int cmd;
    int a = 0;
    int b = 0;
    int asc = 0;
    enum status st;

    st = split_instruction(text, name, args, &n_args);
    if (st != OK) {
        return st;
    }
    cmd = find_command(name);
    if (cmd < 0) {
        return ERR_UNKNOWN;
    }

    switch (cmd) {
    case C_LOAD:
        if (n_args != 2) {
            return ERR_PARAMS;
        }
        st = parse_name(args[0], &a);
        if (st == OK) {
            st = arr_load(&arrays[a], args[1], &skipped);
        }
        if (st == OK) {
            printf("%d. %c loaded: %zu element(s), skipped %zu invalid token(s)\n",
                   number, 'A' + a, arrays[a].len, skipped);
        }
        return st;
    case C_SAVE:
        if (n_args != 2) {
            return ERR_PARAMS;
        }
        st = parse_name(args[0], &a);
        if (st == OK) {
            st = arr_save(&arrays[a], args[1]);
        }
        if (st == OK) {
            printf("%d. %c saved: %zu element(s)\n", number, 'A' + a, arrays[a].len);
        }
        return st;
    case C_RAND:
        if (n_args != 4) {
            return ERR_PARAMS;
        }
        st = parse_name(args[0], &a);
        if (st == OK) {
            st = parse_ll(args[1], &x);
        }
        if (st == OK) {
            st = parse_ll(args[2], &y);
        }
        if (st == OK) {
            st = parse_ll(args[3], &z);
        }
        if (st == OK) {
            st = arr_rand(&arrays[a], x, y, z);
        }
        if (st == OK) {
            printf("%d. %c filled with %zu random element(s)\n", number, 'A' + a, arrays[a].len);
        }
        return st;
    case C_CONCAT:
        if (n_args != 2) {
            return ERR_PARAMS;
        }
        st = parse_name(args[0], &a);
        if (st == OK) {
            st = parse_name(args[1], &b);
        }
        if (st == OK) {
            st = arr_concat(&arrays[a], &arrays[b]);
        }
        if (st == OK) {
            printf("%d. %c = %c + %c, size %zu\n", number, 'A' + a, 'A' + a, 'A' + b, arrays[a].len);
        }
        return st;
    case C_FREE:
        if (n_args != 1) {
            return ERR_PARAMS;
        }
        st = parse_name(args[0], &a);
        if (st == OK) {
            st = arr_free(&arrays[a]);
        }
        if (st == OK) {
            printf("%d. %c cleared\n", number, 'A' + a);
        }
        return st;
    case C_REMOVE:
        if (n_args != 3) {
            return ERR_PARAMS;
        }
        st = parse_name(args[0], &a);
        if (st == OK) {
            st = parse_ll(args[1], &x);
        }
        if (st == OK) {
            st = parse_ll(args[2], &y);
        }
        if (st == OK) {
            st = arr_remove(&arrays[a], x, y);
        }
        if (st == OK) {
            printf("%d. removed %lld element(s) from %c, size %zu\n", number, y, 'A' + a, arrays[a].len);
        }
        return st;
    case C_COPY:
        if (n_args != 4) {
            return ERR_PARAMS;
        }
        st = parse_name(args[0], &a);
        if (st == OK) {
            st = parse_ll(args[1], &x);
        }
        if (st == OK) {
            st = parse_ll(args[2], &y);
        }
        if (st == OK) {
            st = parse_name(args[3], &b);
        }
        if (st == OK) {
            st = arr_copy(&arrays[a], x, y, &arrays[b]);
        }
        if (st == OK) {
            printf("%d. copied %zu element(s) from %c to %c\n", number, arrays[b].len, 'A' + a, 'A' + b);
        }
        return st;
    case C_SORT:
        if (n_args != 1) {
            return ERR_PARAMS;
        }
        st = parse_sort_arg(args[0], &a, &asc);
        if (st == OK) {
            st = arr_sort(&arrays[a], asc);
        }
        if (st == OK) {
            printf("%d. %c sorted %s\n", number, 'A' + a, asc ? "ascending" : "descending");
        }
        return st;
    case C_SHUFFLE:
        if (n_args != 1) {
            return ERR_PARAMS;
        }
        st = parse_name(args[0], &a);
        if (st == OK) {
            st = arr_shuffle(&arrays[a]);
        }
        if (st == OK) {
            printf("%d. %c shuffled\n", number, 'A' + a);
        }
        return st;
    case C_STATS:
        if (n_args != 1) {
            return ERR_PARAMS;
        }
        st = parse_name(args[0], &a);
        if (st == OK) {
            st = arr_stats(&arrays[a], eps, &stats);
        }
        if (st == OK) {
            print_stats(number, (char)('A' + a), &stats);
        }
        return st;
    case C_PRINT:
        if (n_args < 2 || n_args > 3) {
            return ERR_PARAMS;
        }
        st = parse_name(args[0], &a);
        if (st != OK) {
            return st;
        }
        letter = (char)('A' + a);
        if (n_args == 2 && ieq(args[1], "all")) {
            print_all(number, letter, &arrays[a]);
            return OK;
        }
        st = parse_ll(args[1], &x);
        if (st == OK) {
            if (n_args == 3) {
                st = parse_ll(args[2], &y);
            } else {
                y = x;
            }
        }
        if (st == OK) {
            st = check_range(&arrays[a], x, y);
        }
        if (st != OK) {
            return st;
        }
        print_range(number, letter, &arrays[a], (size_t)x, (size_t)y, n_args == 3);
        return OK;
    default:
        return ERR_UNKNOWN;
    }
}

enum status read_file(const char *path, char **buf)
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
    return OK;
}

int main(int argc, char *argv[])
{
    Array arrays[ARRAYS];
    const double eps = 1e-9;
    char *text = NULL;
    char *pos;
    char *semi;
    int number = 0;
    int code = 0;
    int i;
    enum status st;

    if (argc != 2) {
        printf("Error: %s\n", error_text(ERR_ARGS));
        printf("Usage: %s instructions_file\n", argv[0]);
        return 1;
    }

    st = read_file(argv[1], &text);
    if (st != OK) {
        printf("%s: error: %s\n", argv[1], error_text(st));
        return 1;
    }

    srand((unsigned)time(NULL));
    memset(arrays, 0, sizeof(arrays));

    pos = text;
    while (1) {
        semi = strchr(pos, ';');
        if (semi == NULL) {
            if (!is_blank(pos)) {
                number++;
                printf("%d. error: %s\n", number, error_text(ERR_END));
            }
            break;
        }
        *semi = '\0';
        if (!is_blank(pos)) {
            number++;
            st = run_instruction(arrays, pos, number, eps);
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

    for (i = 0; i < ARRAYS; i++) {
        free(arrays[i].data);
    }
    free(text);
    return code;
}