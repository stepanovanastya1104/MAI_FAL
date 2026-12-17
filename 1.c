#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HASHSIZE_START 128
#define HASHSIZE_MAX 1048576

typedef unsigned long long ull;

enum status {
    OK,
    ERR_NULL,
    ERR_ARGS,
    ERR_OPEN,
    ERR_READ,
    ERR_WRITE,
    ERR_FORMAT,
    ERR_MEMORY,
    ERR_EOF
};

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} Buffer;

typedef struct Entry {
    char *name;
    char *value;
    ull cache;
    struct Entry *next;
} Entry;

typedef struct {
    Entry **buckets;
    size_t hashsize;
    size_t count;
    size_t next_check;
} Table;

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
        return "can not write output";
    case ERR_FORMAT:
        return "wrong define directive";
    case ERR_MEMORY:
        return "no memory";
    case ERR_EOF:
        return "end of file";
    default:
        return "unknown error";
    }
}

void buffer_free(Buffer *b) {
    free(b->data);
    b->data = NULL;
    b->len = 0;
    b->cap = 0;
}

enum status buffer_reserve(Buffer *b, size_t extra) {
    char *tmp;
    size_t newcap;
    if (b->len + extra + 1 <= b->cap) {
        return OK;
    }
    newcap = (b->cap == 0) ? 64 : b->cap;
    while (newcap < b->len + extra + 1) {
        if (newcap > ((size_t)-1) / 2) {
            return ERR_MEMORY;
        }
        newcap = newcap * 2;
    }
    tmp = (char *)realloc(b->data, newcap);
    if (tmp == NULL) {
        return ERR_MEMORY;
    }
    b->data = tmp;
    b->cap = newcap;
    return OK;
}

enum status buffer_push(Buffer *b, char c) {
    enum status st = buffer_reserve(b, 1);
    if (st != OK) {
        return st;
    }
    b->data[b->len] = c;
    b->len++;
    b->data[b->len] = '\0';
    return OK;
}

char *copy_string(const char *s) {
    size_t n = strlen(s);
    char *p = (char *)malloc(n + 1);
    if (p == NULL) {
        return NULL;
    }
    memcpy(p, s, n + 1);
    return p;
}

int is_alnum(int c) {
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

int digit_value(int c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'A' && c <= 'Z') {
        return c - 'A' + 10;
    }
    if (c >= 'a' && c <= 'z') {
        return c - 'a' + 36;
    }
    return -1;
}

enum status name_to_number(const char *name, ull *out) {
    ull v = 0;
    size_t i;
    int d;
    if (name == NULL || out == NULL) {
        return ERR_NULL;
    }
    if (name[0] == '\0') {
        return ERR_FORMAT;
    }
    for (i = 0; name[i] != '\0'; i++) {
        d = digit_value((unsigned char)name[i]);
        if (d < 0) {
            return ERR_FORMAT;
        }
        v = v * 62 + (ull)d;
    }
    *out = v;
    return OK;
}

enum status table_init(Table *t, size_t hashsize) {
    if (t == NULL) {
        return ERR_NULL;
    }
    t->buckets = (Entry **)calloc(hashsize, sizeof(Entry *));
    if (t->buckets == NULL) {
        return ERR_MEMORY;
    }
    t->hashsize = hashsize;
    t->count = 0;
    t->next_check = 0;
    return OK;
}

void table_free(Table *t) {
    size_t i;
    Entry *e;
    Entry *next;
    if (t == NULL || t->buckets == NULL) {
        return;
    }
    for (i = 0; i < t->hashsize; i++) {
        e = t->buckets[i];
        while (e != NULL) {
            next = e->next;
            free(e->name);
            free(e->value);
            free(e);
            e = next;
        }
    }
    free(t->buckets);
    t->buckets = NULL;
    t->hashsize = 0;
    t->count = 0;
}

void chain_stats(const Table *t, size_t *mn, size_t *mx) {
    size_t i;
    size_t len;
    const Entry *e;
    *mn = (size_t)-1;
    *mx = 0;
    for (i = 0; i < t->hashsize; i++) {
        len = 0;
        for (e = t->buckets[i]; e != NULL; e = e->next) {
            len++;
        }
        if (len < *mn) {
            *mn = len;
        }
        if (len > *mx) {
            *mx = len;
        }
    }
}

enum status table_rehash(Table *t, size_t newsize) {
    Entry **nb;
    Entry *e;
    Entry *next;
    size_t i;
    size_t idx;
    nb = (Entry **)calloc(newsize, sizeof(Entry *));
    if (nb == NULL) {
        return ERR_MEMORY;
    }
    for (i = 0; i < t->hashsize; i++) {
        e = t->buckets[i];
        while (e != NULL) {
            next = e->next;
            idx = (size_t)(e->cache % newsize);
            e->next = nb[idx];
            nb[idx] = e;
            e = next;
        }
    }
    free(t->buckets);
    t->buckets = nb;
    t->hashsize = newsize;
    return OK;
}

enum status table_balance(Table *t) {
    size_t mn;
    size_t mx;
    enum status st;
    while (t->count >= t->hashsize && t->count >= t->next_check &&
           t->hashsize < HASHSIZE_MAX) {
        chain_stats(t, &mn, &mx);
        if (mx < 2 * mn) {
            t->next_check = t->count + t->hashsize;
            return OK;
        }
        st = table_rehash(t, t->hashsize * 2);
        if (st != OK) {
            return st;
        }
        t->next_check = 0;
    }
    return OK;
}

enum status table_set(Table *t, const char *name, const char *value) {
    Entry *e;
    char *v;
    ull num;
    size_t idx;
    enum status st;
    if (t == NULL || name == NULL || value == NULL) {
        return ERR_NULL;
    }
    st = name_to_number(name, &num);
    if (st != OK) {
        return st;
    }
    idx = (size_t)(num % t->hashsize);
    for (e = t->buckets[idx]; e != NULL; e = e->next) {
        if (strcmp(e->name, name) == 0) {
            v = copy_string(value);
            if (v == NULL) {
                return ERR_MEMORY;
            }
            free(e->value);
            e->value = v;
            return OK;
        }
    }
    e = (Entry *)malloc(sizeof(Entry));
    if (e == NULL) {
        return ERR_MEMORY;
    }
    e->name = copy_string(name);
    e->value = copy_string(value);
    if (e->name == NULL || e->value == NULL) {
        free(e->name);
        free(e->value);
        free(e);
        return ERR_MEMORY;
    }
    e->cache = num;
    e->next = t->buckets[idx];
    t->buckets[idx] = e;
    t->count++;
    return table_balance(t);
}

enum status table_find(const Table *t, const char *name, const Entry **out) {
    const Entry *e;
    ull num;
    enum status st;
    if (t == NULL || name == NULL || out == NULL) {
        return ERR_NULL;
    }
    *out = NULL;
    st = name_to_number(name, &num);
    if (st != OK) {
        return st;
    }
    for (e = t->buckets[num % t->hashsize]; e != NULL; e = e->next) {
        if (strcmp(e->name, name) == 0) {
            *out = e;
            break;
        }
    }
    return OK;
}

enum status read_line(FILE *f, Buffer *line, int *has_nl) {
    int c;
    enum status st;
    line->len = 0;
    *has_nl = 0;
    st = buffer_reserve(line, 0);
    if (st != OK) {
        return st;
    }
    line->data[0] = '\0';
    c = fgetc(f);
    if (c == EOF) {
        return ferror(f) ? ERR_READ : ERR_EOF;
    }
    while (c != EOF && c != '\n') {
        st = buffer_push(line, (char)c);
        if (st != OK) {
            return st;
        }
        c = fgetc(f);
    }
    if (c == '\n') {
        *has_nl = 1;
    } else if (ferror(f)) {
        return ERR_READ;
    }
    return OK;
}

int is_define_line(const char *s) {
    return strncmp(s, "#define", 7) == 0 && (s[7] == ' ' || s[7] == '\t');
}

enum status parse_define(char *line, char **name, char **value) {
    size_t i = 7;
    size_t name_start;
    size_t name_end;
    size_t len;
    char *val;
    if (line == NULL || name == NULL || value == NULL) {
        return ERR_NULL;
    }
    while (line[i] == ' ' || line[i] == '\t') {
        i++;
    }
    name_start = i;
    while (is_alnum((unsigned char)line[i])) {
        i++;
    }
    name_end = i;
    if (name_end == name_start) {
        return ERR_FORMAT;
    }
    if (line[i] != '\0' && line[i] != ' ' && line[i] != '\t' && line[i] != '\r') {
        return ERR_FORMAT;
    }
    while (line[i] == ' ' || line[i] == '\t') {
        i++;
    }
    if (i == name_end) {
        val = line + name_end;
    } else {
        val = line + i;
    }
    len = strlen(val);
    if (len > 0 && val[len - 1] == '\r') {
        val[len - 1] = '\0';
    }
    line[name_end] = '\0';
    *name = line + name_start;
    *value = val;
    return OK;
}

enum status flush_token(const Table *t, Buffer *tok, FILE *out) {
    const Entry *e = NULL;
    enum status st;
    if (tok->len == 0) {
        return OK;
    }
    st = table_find(t, tok->data, &e);
    if (st != OK) {
        return st;
    }
    if (e != NULL) {
        if (fputs(e->value, out) == EOF) {
            return ERR_WRITE;
        }
    } else if (fwrite(tok->data, 1, tok->len, out) != tok->len) {
        return ERR_WRITE;
    }
    tok->len = 0;
    tok->data[0] = '\0';
    return OK;
}

enum status feed_char(const Table *t, Buffer *tok, int c, FILE *out) {
    enum status st;
    if (is_alnum(c)) {
        return buffer_push(tok, (char)c);
    }
    st = flush_token(t, tok, out);
    if (st != OK) {
        return st;
    }
    if (fputc(c, out) == EOF) {
        return ERR_WRITE;
    }
    return OK;
}

int main(int argc, char *argv[]) {
    FILE *f;
    Table table;
    Buffer line = {NULL, 0, 0};
    Buffer token = {NULL, 0, 0};
    char *name;
    char *value;
    size_t i;
    int has_nl = 0;
    int has_text = 0;
    int c;
    int code = 0;
    enum status st;
    if (argc != 2) {
        printf("Error: %s\n", error_text(ERR_ARGS));
        printf("Usage: %s text_file\n", argv[0]);
        return 1;
    }
    f = fopen(argv[1], "r");
    if (f == NULL) {
        printf("%s: error: %s\n", argv[1], error_text(ERR_OPEN));
        return 1;
    }
    st = table_init(&table, HASHSIZE_START);
    if (st != OK) {
        printf("Error: %s\n", error_text(st));
        fclose(f);
        return 1;
    }
    while (1) {
        st = read_line(f, &line, &has_nl);
        if (st != OK) {
            break;
        }
        if (!is_define_line(line.data)) {
            has_text = 1;
            break;
        }
        st = parse_define(line.data, &name, &value);
        if (st == OK) {
            st = table_set(&table, name, value);
        }
        if (st != OK) {
            break;
        }
    }
    if (st == ERR_EOF) {
        st = OK;
    }
    if (st == OK && has_text) {
        for (i = 0; i < line.len && st == OK; i++) {
            st = feed_char(&table, &token, (unsigned char)line.data[i], stdout);
        }
        if (st == OK && has_nl) {
            st = feed_char(&table, &token, '\n', stdout);
        }
        while (st == OK) {
            c = fgetc(f);
            if (c == EOF) {
                break;
            }
            st = feed_char(&table, &token, c, stdout);
        }
        if (st == OK && ferror(f)) {
            st = ERR_READ;
        }
        if (st == OK) {
            st = flush_token(&table, &token, stdout);
        }
    }
    if (st != OK) {
        printf("\nError: %s\n", error_text(st));
        code = 1;
    }
    buffer_free(&line);
    buffer_free(&token);
    table_free(&table);
    fclose(f);
    return code;
}