#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <stdarg.h>

typedef enum {
    INVALID_INPUT = 0,
    OK = 1,
    INVALID_MEMORY = 2,
    FILE_ERROR = 3,
    OVERFLOW = 4
} status_t;

int my_strlen(const char *s) {
    if (s == NULL)
        return 0;
    int len = 0;
    while (s[len] != '\0')
        ++len;
    return len;
}

int my_strncmp(const char *a, const char *b, int n) {
    for (int i = 0; i < n; ++i) {
        if (a[i] != b[i])
            return (unsigned char)a[i] - (unsigned char)b[i];
        if (a[i] == '\0')
            return 0;
    }
    return 0;
}

status_t validate_uint(const char *s, unsigned *n) {
    if (s == NULL || n == NULL || *s == '\0')
        return INVALID_INPUT;
    unsigned k = 0;
    for (const char *c = s; *c != '\0'; ++c) {
        if (*c < '0' || *c > '9')
            return INVALID_INPUT;
        unsigned d = (unsigned)(*c - '0');
        if (k > (UINT_MAX - d) / 10)
            return OVERFLOW;
        k = k * 10 + d;
    }
    *n = k;
    return OK;
}

status_t read_file(const char *path, char **buf, int *size) {
    if (path == NULL || buf == NULL || size == NULL)
        return INVALID_INPUT;
    FILE *f = fopen(path, "rb");
    if (f == NULL)
        return FILE_ERROR;
    int cap = 4096;
    int len = 0;
    char *data = malloc((cap + 1) * sizeof(char));
    if (data == NULL) {
        fclose(f);
        return INVALID_MEMORY;
    }
    int ch;
    while ((ch = fgetc(f)) != EOF) {
        if (len + 1 >= cap) {
            int new_cap = cap * 2;
            char *tmp = realloc(data, (new_cap + 1) * sizeof(char));
            if (tmp == NULL) {
                free(data);
                fclose(f);
                return INVALID_MEMORY;
            }
            data = tmp;
            cap = new_cap;
        }
        data[len++] = (char)ch;
    }
    data[len] = '\0';
    fclose(f);
    *buf = data;
    *size = len;
    return OK;
}

status_t find_in_buffer(const char *buf, int buf_len, const char *sub, int sub_len, const char *file_path) {
    if (buf == NULL || sub == NULL || file_path == NULL)
        return INVALID_INPUT;
    if (sub_len == 0)
        return INVALID_INPUT;
    printf("File: %s\n", file_path);
    int count = 0;
    for (int i = 0; i + sub_len <= buf_len; ++i) {
        if (my_strncmp(buf + i, sub, sub_len) == 0) {
            int line = 1;
            int col = 0;
            for (int j = 0; j < i; ++j) {
                if (buf[j] == '\n') {
                    ++line;
                    col = 0;
                } else {
                    ++col;
                }
            }
            printf("line %d, char %d\n", line, col + 1);
            ++count;
        }
    }
    printf("Total: %d\n", count);
    return OK;
}

status_t find_in_files(const char *substr, int count, ...) {
    if (substr == NULL || count < 0)
        return INVALID_INPUT;
    int sub_len = my_strlen(substr);
    if (sub_len == 0)
        return INVALID_INPUT;
    va_list ap;
    va_start(ap, count);
    status_t result = OK;
    for (int i = 0; i < count; ++i) {
        const char *path = va_arg(ap, const char *);
        if (path == NULL) {
            printf("Invalid path #%d\n", i + 1);
            result = INVALID_INPUT;
            continue;
        }
        char *buf = NULL;
        int buf_len = 0;
        status_t st = read_file(path, &buf, &buf_len);
        if (st != OK) {
            printf("Cannot read file: %s\n", path);
            result = FILE_ERROR;
            continue;
        }
        find_in_buffer(buf, buf_len, substr, sub_len, path);
        free(buf);
    }
    va_end(ap);
    return result;
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        printf("Invalid number of arguments\n");
        return 1;
    }
    const char *substr = argv[1];
    unsigned count_u;
    status_t st = validate_uint(argv[2], &count_u);
    if (st != OK) {
        printf("Invalid count\n");
        return 1;
    }
    int count = (int)count_u;
    if (argc != 3 + count) {
        printf("Invalid number of arguments for count %d\n", count);
        return 1;
    }
    switch (count) {
        case 0:
            printf("No files to search\n");
            return 0;
        case 1:
            st = find_in_files(substr, 1, argv[3]);
            break;
        case 2:
            st = find_in_files(substr, 2, argv[3], argv[4]);
            break;
        case 3:
            st = find_in_files(substr, 3, argv[3], argv[4], argv[5]);
            break;
        case 4:
            st = find_in_files(substr, 4, argv[3], argv[4], argv[5], argv[6]);
            break;
        case 5:
            st = find_in_files(substr, 5, argv[3], argv[4], argv[5], argv[6], argv[7]);
            break;
        default:
            printf("Count > 5 not supported in switch\n");
            return 1;
    }
    if (st != OK) {
        printf("Some files could not be processed\n");
        return 1;
    }
    return 0;
}