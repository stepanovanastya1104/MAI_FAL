#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

typedef enum {
    INVALID_INPUT = 0,
    OK = 1,
    INVALID_MEMORY = 2,
    ZERO_ERROR = 3,
    EPS_TOO_BIG = 4,
    EPS_TOO_SMALL = 5,
    UNDEFINED = 6,
    OVERFLOW = 7,
    FILE_ERROR = 8
} status_t;

typedef enum {
    FLAG_R,
    FLAG_A,
    FLAG_UNKNOWN
} flag_t;

status_t parse_flag(const char *s, flag_t *f) {
    if (s == NULL || f == NULL)
        return INVALID_INPUT;
    if (s[0] != '-' && s[0] != '/')
        return INVALID_INPUT;
    if (strlen(s) != 2)
        return INVALID_INPUT;
    switch (s[1]) {
        case 'r': *f = FLAG_R; return OK;
        case 'a': *f = FLAG_A; return OK;
        default:  return INVALID_INPUT;
    }
}

int read_lex(FILE *f, char *buf, int size) {
    if (f == NULL || buf == NULL || size < 2)
        return 0;
    int ch;
    int i = 0;
    while ((ch = fgetc(f)) != EOF) {
        if (ch != ' ' && ch != '\t' && ch != '\n')
            break;
    }
    if (ch == EOF)
        return 0;
    while (ch != EOF && ch != ' ' && ch != '\t' && ch != '\n') {
        if (i < size - 1)
            buf[i++] = (char)ch;
        ch = fgetc(f);
    }
    buf[i] = '\0';
    return 1;
}

void write_lex(FILE *f, const char *tok, int *first) {
    if (f == NULL || tok == NULL || first == NULL)
        return;
    if (*first == 0)
        fputc(' ', f);
    fputs(tok, f);
    *first = 0;
}

status_t option_r(int argc, char *argv[]) {
    if (argc != 5)
        return INVALID_INPUT;
    const char *path1 = argv[2], *path2 = argv[3], *path_out = argv[4];
    FILE *f1 = fopen(path1, "r");
    if (f1 == NULL)
        return FILE_ERROR;
    FILE *f2 = fopen(path2, "r");
    if (f2 == NULL) {
        fclose(f1);
        return FILE_ERROR;
    }
    FILE *out = fopen(path_out, "w");
    if (out == NULL) {
        fclose(f1);
        fclose(f2);
        return FILE_ERROR;
    }
    char buf1[256], buf2[256];
    int first = 1;
    int r1, r2;
    while (1) {
        r1 = read_lex(f1, buf1, sizeof(buf1));
        r2 = read_lex(f2, buf2, sizeof(buf2));
        if (!r1 && !r2)
            break;
        if (r1)
            write_lex(out, buf1, &first);
        if (r2)
            write_lex(out, buf2, &first);
    }
    while (read_lex(f1, buf1, sizeof(buf1)))
        write_lex(out, buf1, &first);
    while (read_lex(f2, buf2, sizeof(buf2)))
        write_lex(out, buf2, &first);
    fputc('\n', out);
    fclose(f1);
    fclose(f2);
    fclose(out);
    return OK;
}

void to_lower(char *s){
    if (s == NULL)
        return;
    for (int i = 0; s[i] != '\0'; ++i) {
        if (s[i] >= 'A' && s[i] <= 'Z')
            s[i] = s[i] - 'A' + 'a';
    }
}

void to_ascii_base(const char *s, int base, FILE *out) {
    if (s == NULL || out == NULL)
        return;
    for (int i = 0; s[i] != '\0'; ++i) {
        int code = (unsigned char)s[i];
        char digits[32];
        int len = 0;
        if (code == 0) {
            digits[len++] = '0';
        } else {
            while (code > 0) {
                int d = code % base;
                digits[len++] = (d < 10) ? ('0' + d) : ('a' + d - 10);
                code /= base;
            }
        }
        for (int j = len - 1; j >= 0; --j)
            fputc(digits[j], out);
    }
}

status_t option_a(int argc, char *argv[]) {
    if (argc != 4)
        return INVALID_INPUT;
    const char *path_in = argv[2];
    const char *path_out = argv[3];
    FILE *in = fopen(path_in, "r");
    if (in == NULL)
        return FILE_ERROR;
    FILE *out = fopen(path_out, "w");
    if (out == NULL) {
        fclose(in);
        return FILE_ERROR;
    }
    char buf[256];
    int n = 0;
    int first = 1;
    while (read_lex(in, buf, sizeof(buf))) {
        n++;
        if (!first)
            fputc(' ', out);
        first = 0;
        if (n % 10 == 0) {
            to_lower(buf);
            to_ascii_base(buf, 4, out);
        }
        else if (n % 5 == 0) {
            to_ascii_base(buf, 8, out);
        }
        else if (n % 2 == 0) {
            to_lower(buf);
            fputs(buf, out);
        }
        else {
            fputs(buf, out);
        }
    }
    fputc('\n', out);
    fclose(in);
    fclose(out);
    return OK;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Invalid number of arguments\n");
        return 1;
    }
    flag_t flag;
    status_t st = parse_flag(argv[1], &flag);
    if (st != OK) {
        printf("Invalid flag\n");
        return 1;
    }
    switch (flag) {
        case FLAG_R: {
            st = option_r(argc, argv);
            switch (st) {
                case INVALID_INPUT:
                    printf("Invalid number of arguments for -r\n");
                    return 1;
                case FILE_ERROR:
                    printf("Cannot open file\n");
                    return 1;
                case OK:
                    break;
                default:
                    return 1;
            }
            break;
        }
        case FLAG_A: {
            st = option_a(argc, argv);
            switch (st) {
                case INVALID_INPUT:
                    printf("Invalid number of arguments for -a\n");
                    return 1;
                case FILE_ERROR:
                    printf("Cannot open file\n");
                    return 1;
                case OK:
                    break;
                default:
                    return 1;
            }
            break;
        }
        default:
            return 1;
    }
    return 0;
}