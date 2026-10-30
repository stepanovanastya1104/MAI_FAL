#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

typedef enum {
    INVALID_INPUT = 0,
    OK = 1,
    INVALID_MEMORY = 2,
    OVERFLOW = 3
} status_t;

typedef struct {
    char *filename;
    unsigned size;
    unsigned importance;
} File;

typedef struct {
    File *data;
    int count;
} FileArray;

typedef struct {
    File *picked;
    int picked_count;
    unsigned total_size;
    unsigned total_importance;
} BackupResult;


int my_strlen(const char *s) {
    if (s == NULL)
        return 0;
    int len = 0;
    while (s[len] != '\0')
        ++len;
    return len;
}


int my_isdigit(char c) {
    return c >= '0' && c <= '9';
}

int my_isspace(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

int my_strcmp(const char *a, const char *b) {
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i])
            return (unsigned char)a[i] - (unsigned char)b[i];
        ++i;
    }
    return (unsigned char)a[i] - (unsigned char)b[i];
}

status_t parse_uint(const char **p, const char *end, unsigned *out) {
    if (p == NULL || *p == NULL || out == NULL)
        return INVALID_INPUT;
    if (*p >= end)
        return INVALID_INPUT;
    unsigned k = 0;
    int any = 0;
    while (*p < end && my_isdigit(**p)) {
        any = 1;
        unsigned d = (unsigned)(**p - '0');
        if (k > (UINT_MAX - d) / 10)
            return OVERFLOW;
        k = k * 10 + d;
        ++(*p);
    }
    if (!any)
        return INVALID_INPUT;
    *out = k;
    return OK;
}

status_t parse_filename(const char **p, const char *end, char **out) {
    if (p == NULL || *p == NULL || out == NULL)
        return INVALID_INPUT;
    if (*p >= end)
        return INVALID_INPUT;
    const char *start = *p;
    while (*p < end && !my_isspace(**p))
        ++(*p);
    int len = (int)(*p - start);
    if (len == 0)
        return INVALID_INPUT;
    char *word = malloc((len + 1) * sizeof(char));
    if (word == NULL)
        return INVALID_MEMORY;
    for (int i = 0; i < len; ++i)
        word[i] = start[i];
    word[len] = '\0';
    *out = word;
    return OK;
}

void skip_spaces(const char **p, const char *end) {
    while (*p < end && my_isspace(**p))
        ++(*p);
}

status_t read_line(FILE *f, char **line) {
    if (f == NULL || line == NULL)
        return INVALID_INPUT;
    int cap = 128;
    int len = 0;
    char *buf = malloc(cap * sizeof(char));
    if (buf == NULL)
        return INVALID_MEMORY;
    int ch;
    while ((ch = fgetc(f)) != EOF && ch != '\n') {
        if (len + 1 >= cap) {
            int new_cap = cap * 2;
            char *tmp = realloc(buf, new_cap * sizeof(char));
            if (tmp == NULL) {
                free(buf);
                return INVALID_MEMORY;
            }
            buf = tmp;
            cap = new_cap;
        }
        buf[len++] = (char)ch;
    }
    if (ch == EOF && len == 0) {
        free(buf);
        return INVALID_INPUT;
    }
    buf[len] = '\0';
    *line = buf;
    return OK;
}

void free_files(FileArray *fa) {
    if (fa == NULL || fa->data == NULL)
        return;
    for (int i = 0; i < fa->count; ++i)
        free(fa->data[i].filename);
    free(fa->data);
    fa->data = NULL;
    fa->count = 0;
}

status_t choose_files(const File *files, int n, unsigned capacity, BackupResult *result) {
    if (files == NULL || result == NULL)
        return INVALID_INPUT;
    if (n < 0)
        return INVALID_INPUT;
    result->picked = NULL;
    result->picked_count = 0;
    result->total_size = 0;
    result->total_importance = 0;
    if (n == 0 || capacity == 0) {
        return OK;
    }

    int w = (int)capacity;
    unsigned **tbl = malloc((size_t)(n + 1) * sizeof(unsigned *));
    if (tbl == NULL)
        return INVALID_MEMORY;
    for (int i = 0; i <= n; ++i) {
        tbl[i] = malloc((size_t)(w + 1) * sizeof(unsigned));
        if (tbl[i] == NULL) {
            for (int j = 0; j < i; ++j)
                free(tbl[j]);
            free(tbl);
            return INVALID_MEMORY;
        }
        for (int w2 = 0; w2 <= w; ++w2)
            tbl[i][w2] = 0;
    }
    for (int i = 1; i <= n; ++i) {
        unsigned size = files[i - 1].size;
        unsigned imp  = files[i - 1].importance;
        for (int w2 = 0; w2 <= w; ++w2) {
            tbl[i][w2] = tbl[i - 1][w2];
            if ((unsigned)w2 >= size) {
                unsigned cand = tbl[i - 1][w2 - size] + imp;
                if (cand > tbl[i][w2])
                    tbl[i][w2] = cand;
            }
        }
    }
    unsigned *chosen = malloc((size_t)n * sizeof(unsigned));
    if (chosen == NULL) {
        for (int i = 0; i <= n; ++i)
            free(tbl[i]);
        free(tbl);
        return INVALID_MEMORY;
    }
    for (int i = 0; i < n; ++i)
        chosen[i] = 0;
    int w2 = w;
    for (int i = n; i >= 1; --i) {
        if (tbl[i][w2] != tbl[i - 1][w2]) {
            chosen[i - 1] = 1;
            w2 -= (int)files[i - 1].size;
        }
    }
    unsigned total_size = 0, total_imp = 0;
    int picked = 0;
    for (int i = 0; i < n; ++i) {
        if (chosen[i]) {
            total_size += files[i].size;
            total_imp += files[i].importance;
            ++picked;
        }
    }
    File *picked_arr = NULL;
    if (picked > 0) {
        picked_arr = malloc((size_t)picked * sizeof(File));
        if (picked_arr == NULL) {
            free(chosen);
            for (int i = 0; i <= n; ++i)
                free(tbl[i]);
            free(tbl);
            return INVALID_MEMORY;
        }
        int pos = 0;
        for (int i = 0; i < n; ++i) {
            if (chosen[i]) {
                picked_arr[pos] = files[i];   /* заём: имена принадлежат files */
                ++pos;
            }
        }
    }
    result->picked = picked_arr;
    result->picked_count = picked;
    result->total_size = total_size;
    result->total_importance = total_imp;
    free(chosen);
    for (int i = 0; i <= n; ++i)
        free(tbl[i]);
    free(tbl);
    return OK;
}


int main() {
    char *line = NULL;
    status_t st = read_line(stdin, &line);
    if (st != OK) {
        printf("Invalid input\n");
        return 1;
    }
    const char *p = line;
    const char *end = line + my_strlen(line);
    skip_spaces(&p, end);
    unsigned n_u;
    st = parse_uint(&p, end, &n_u);
    if (st != OK) {
        free(line); printf("Invalid n\n"); return 1;
    }
    skip_spaces(&p, end);
    unsigned capacity;
    st = parse_uint(&p, end, &capacity);
    if (st != OK) {
        free(line); printf("Invalid capacity\n"); return 1;
    }
    free(line);
    line = NULL;
    if (n_u == 0) {
        printf("TOTAL_SIZE 0\n");
        printf("TOTAL_IMPORTANCE 0\n");
        printf("FILES 0\n");
        return 0;
    }
    int n = (int)n_u;
    FileArray fa;
    fa.data = malloc(n * sizeof(File));
    fa.count = 0;
    if (fa.data == NULL) {
        printf("Memory error\n");
        return 1;
    }
    for (int i = 0; i < n; ++i) {
        st = read_line(stdin, &line);
        if (st != OK) {
            printf("Invalid input at file #%d\n", i + 1);
            free_files(&fa);
            return 1;
        }
        const char *pp = line;
        const char *ee = line + my_strlen(line);
        skip_spaces(&pp, ee);
        char *name = NULL;
        st = parse_filename(&pp, ee, &name);
        if (st != OK) {
            printf("Invalid filename at line %d\n", i + 1);
            free(line);
            free_files(&fa);
            return 1;
        }
        skip_spaces(&pp, ee);
        unsigned size;
        st = parse_uint(&pp, ee, &size);
        if (st != OK || size == 0) {
            printf("Invalid size at line %d\n", i + 1);
            free(name);
            free(line);
            free_files(&fa);
            return 1;
        }
        skip_spaces(&pp, ee);
        unsigned imp;
        st = parse_uint(&pp, ee, &imp);
        if (st != OK) {
            printf("Invalid importance at line %d\n", i + 1);
            free(name);
            free(line);
            free_files(&fa);
            return 1;
        }
        for (int j = 0; j < i; ++j) {
            if (my_strcmp(fa.data[j].filename, name) == 0) {
                printf("Duplicate filename at line %d\n", i + 1);
                free(name);
                free(line);
                free_files(&fa);
                return 1;
            }
        }
        fa.data[i].filename = name;
        fa.data[i].size = size;
        fa.data[i].importance = imp;
        ++fa.count;
        free(line);
        line = NULL;
    }
    BackupResult result;
    result.picked = NULL;
    result.picked_count = 0;
    result.total_size = 0;
    result.total_importance = 0;
    st = choose_files(fa.data, fa.count, capacity, &result);
    if (st != OK) {
        printf("choose_files failed\n");
        free_files(&fa);
        return 1;
    }
    printf("TOTAL_SIZE %u\n", result.total_size);
    printf("TOTAL_IMPORTANCE %u\n", result.total_importance);
    printf("FILES %d\n", result.picked_count);
    for (int i = 0; i < result.picked_count; ++i)
        printf("%s\n", result.picked[i].filename);
    free(result.picked);
    free_files(&fa);
    return 0;
}