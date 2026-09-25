#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <string.h>
#include <math.h>

typedef enum {
    INVALID_INPUT = 0,
    OK = 1,
    INVALID_MEMORY = 2,
    ZERO_ERROR = 3,
    EPS_TOO_BIG = 4,
    EPS_TOO_SMALL = 5,
    OVERFLOW = 6
} status_t;

typedef enum {
    FLAG_D = 'd',
    FLAG_I = 'i',
    FLAG_S = 's',
    FLAG_A = 'a',
    FLAG_UNKNOWN = 0
} flag_t;

status_t parse_flag(const char *s, flag_t *f, int *has_n) {
    if (s == NULL || f == NULL || has_n == NULL)
        return INVALID_INPUT;
    if (s[0] != '-' && s[0] != '/')
        return INVALID_INPUT;
    const int len = strlen(s);
    char letter;
    if (len == 2) {
        *has_n = 0;
        letter = s[1];
    } else if (len == 3 && s[1] == 'n') {
        *has_n = 1;
        letter = s[2];
    } else {
        return INVALID_INPUT;
    }
    switch (letter) {
        case 'd': *f = FLAG_D; return OK;
        case 'i': *f = FLAG_I; return OK;
        case 's': *f = FLAG_S; return OK;
        case 'a': *f = FLAG_A; return OK;
        default:  return INVALID_INPUT;
    }
}

status_t make_out_path(const char *in_path, int has_n, const char *given, char *out_path) {
    if (in_path == NULL || out_path == NULL)
        return INVALID_INPUT;
    if (has_n) {
        if (given == NULL)
            return INVALID_INPUT;
        strcpy(out_path, given);
        return OK;
    }
    const char *slash = strrchr(in_path, '/'), *basename;
    int dir_len;
    if (slash != NULL) {
        basename = slash + 1;
        dir_len = slash - in_path + 1;
    } else {
        basename = in_path;
        dir_len = 0;
    }
    if (dir_len > 0) {
        strncpy(out_path, in_path, dir_len);
        out_path[dir_len] = '\0';
    } else {
        out_path[0] = '\0';
    }
    strcat(out_path, "out_");
    strcat(out_path, basename);
    return OK;
}

status_t option_d(FILE *in, FILE *out) {
    int w;
    while ((w = fgetc(in)) != EOF) {
        if (w >= '0' && w <= '9')
            continue;
        fputc(w, out);
    }
    return OK;
}

status_t option_i(FILE *in, FILE *out) {
    int w;
    int cnt = 0;
    int flag = 0;
    while ((w = fgetc(in)) != EOF) {
        flag = 1;
        if (w == '\n') {
            fprintf(out, "%d\n", cnt);
            cnt = 0;
            flag = 0;
        } else if ((w >= 'a' && w <= 'z') || (w >= 'A' && w <= 'Z')) {
            ++cnt;
        }
    }
    if (flag)
        fprintf(out, "%d\n", cnt);
    return OK;
}

status_t option_s(FILE *in, FILE *out) {
    int w;
    int cnt = 0;
    int flag = 0;
    while ((w = fgetc(in)) != EOF) {
        flag = 1;
        if (w == '\n') {
            fprintf(out, "%d\n", cnt);
            cnt = 0;
            flag = 0;
        } else if (!((w >= 'a' && w <= 'z') || (w >= 'A' && w <= 'Z') || (w >= '0' && w <= '9') || (w == ' '))) {
            ++cnt;
        }
    }
    if (flag)
        fprintf(out, "%d\n", cnt);
    return OK;
}

status_t option_a(FILE *in, FILE *out) {
    int w;
    while ((w = fgetc(in)) != EOF) {
        if (w >= '0' && w <= '9')
            fputc(w, out);
        else if (w == '\n')
            fputc(w, out);
        else
            fprintf(out, "%02X", w);
    }
    return OK;
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        printf("Invalid number of arguments\n");
        return 1;
    }
    flag_t flag;
    int has_n = 0;
    status_t st = parse_flag(argv[1], &flag, &has_n);
    if (st != OK) {
        printf("Invalid flag\n");
        return 1;
    }
    if (has_n == 1) {
        if (argc != 4) {
            printf("Invalid number of arguments\n");
            return 1;
        }
    } else {
        if (argc != 3) {
            printf("Invalid number of arguments\n");
            return 1;
        }
    }
    const char *in_path = argv[2];
    const char *given;
    if (has_n == 1)
        given = argv[3];
    else
        given = NULL;
    char out_path[256];
    st = make_out_path(in_path, has_n, given, out_path);
    if (st != OK) {
        printf("Cannot make output path\n");
        return 1;
    }
    if (strcmp(in_path, out_path) == 0) {
        printf("Output path already exists\n");
        return 1;
    }
    FILE *in = fopen(in_path, "r");
    if (in == NULL) {
        printf("Cannot open input file\n");
        return 1;
    }
    FILE *out = fopen(out_path, "w");
    if (out == NULL) {
        printf("Cannot open output file\n");
        return 1;
    }
    switch (flag) {
        case FLAG_D: st = option_d(in, out); break;
        case FLAG_I: st = option_i(in, out); break;
        case FLAG_S: st = option_s(in, out); break;
        case FLAG_A: st = option_a(in, out); break;
        default:     return 1;
    }
    fclose(in);
    fclose(out);
    if (st != OK) {
        printf("Processing error\n");
        return 1;
    }
    return 0;
}