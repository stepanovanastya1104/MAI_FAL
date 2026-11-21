#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_LEN 64
#define LINE_LEN 1024
#define PREFIX_LEN 2500

enum status {
    OK,
    ERR_NULL,
    ERR_ARGS,
    ERR_OPEN,
    ERR_READ,
    ERR_WRITE,
    ERR_SYNTAX,
    ERR_NAME_LEN,
    ERR_LINE_LEN,
    ERR_DEPTH,
    ERR_MEMORY
};

struct node {
    char name[NAME_LEN];
    struct node *child;
    struct node *next;
};

void free_tree(struct node *t) {
    struct node *c;
    struct node *tmp;
    if (t == NULL) {
        return;
    }
    c = t->child;
    while (c != NULL) {
        tmp = c;
        c = c->next;
        free_tree(tmp);
    }
    free(t);
}


void skip_spaces(const char *s, int *pos) {
    while (s[*pos] == ' ' || s[*pos] == '\t') {
        (*pos)++;
    }
}

int is_name_char(char c) {
    return c != '\0' && c != ' ' && c != '\t' && c != '(' && c != ')' && c != ',';
}

enum status parse_node(const char *s, int *pos, struct node **out) {
    struct node *n;
    struct node *child = NULL;
    struct node *last = NULL;
    int len = 0;
    enum status st;
    if (s == NULL || pos == NULL || out == NULL) {
        return ERR_NULL;
    }
    skip_spaces(s, pos);
    n = (struct node *)malloc(sizeof(struct node));
    if (n == NULL) {
        return ERR_MEMORY;
    }
    n->child = NULL;
    n->next = NULL;
    while (is_name_char(s[*pos])) {
        if (len >= NAME_LEN - 1) {
            free(n);
            return ERR_NAME_LEN;
        }
        n->name[len] = s[*pos];
        len++;
        (*pos)++;
    }
    n->name[len] = '\0';
    if (len == 0) {
        free(n);
        return ERR_SYNTAX;
    }
    skip_spaces(s, pos);
    if (s[*pos] == '(') {
        (*pos)++;
        while (1) {
            st = parse_node(s, pos, &child);
            if (st != OK) {
                free_tree(n);
                return st;
            }
            if (last == NULL) {
                n->child = child;
            } else {
                last->next = child;
            }
            last = child;
            skip_spaces(s, pos);
            if (s[*pos] == ',') {
                (*pos)++;
            } else if (s[*pos] == ')') {
                (*pos)++;
                break;
            } else {
                free_tree(n);
                return ERR_SYNTAX;
            }
        }
    }
    *out = n;
    return OK;
}

enum status build_tree(const char *line, struct node **root) {
    int pos = 0;
    struct node *t = NULL;
    enum status st;
    if (line == NULL || root == NULL) {
        return ERR_NULL;
    }
    st = parse_node(line, &pos, &t);
    if (st != OK) {
        return st;
    }
    skip_spaces(line, &pos);
    if (line[pos] != '\0') {
        free_tree(t);
        return ERR_SYNTAX;
    }
    *root = t;
    return OK;
}


enum status print_children(FILE *out, const struct node *t, char *prefix, int len) {
    const struct node *c;
    int last;
    enum status st;
    for (c = t->child; c != NULL; c = c->next) {
        last = (c->next == NULL);
        if (fprintf(out, "%s%s%s\n", prefix, last ? "`-- " : "|-- ", c->name) < 0) {
            return ERR_WRITE;
        }
        if (c->child != NULL) {
            if (len + 4 >= PREFIX_LEN) {
                return ERR_DEPTH;
            }
            strcpy(prefix + len, last ? "    " : "|   ");
            st = print_children(out, c, prefix, len + 4);
            prefix[len] = '\0';
            if (st != OK) {
                return st;
            }
        }
    }
    return OK;
}

enum status print_tree(FILE *out, const struct node *root) {
    char prefix[PREFIX_LEN];
    if (out == NULL || root == NULL) {
        return ERR_NULL;
    }
    prefix[0] = '\0';
    if (fprintf(out, "%s\n", root->name) < 0) {
        return ERR_WRITE;
    }
    return print_children(out, root, prefix, 0);
}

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
    case ERR_SYNTAX:
        return "wrong bracket expression";
    case ERR_NAME_LEN:
        return "name is too long";
    case ERR_LINE_LEN:
        return "line is too long";
    case ERR_DEPTH:
        return "tree is too deep";
    case ERR_MEMORY:
        return "no memory";
    default:
        return "unknown error";
    }
}

enum status process(FILE *in, FILE *out) {
    char line[LINE_LEN];
    struct node *root;
    size_t len;
    int number = 0;
    enum status st;
    while (fgets(line, sizeof(line), in) != NULL) {
        number++;
        if (strchr(line, '\n') == NULL && !feof(in)) {
            return ERR_LINE_LEN;
        }
        len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[len - 1] = '\0';
            len--;
        }
        if (len == 0) {
            continue;
        }
        root = NULL;
        st = build_tree(line, &root);
        if (st == ERR_MEMORY) {
            return st;
        }
        if (st != OK) {
            printf("line %d: error: %s\n", number, error_text(st));
            continue;
        }
        if (fprintf(out, "Expression %d: %s\n", number, line) < 0) {
            free_tree(root);
            return ERR_WRITE;
        }
        st = print_tree(out, root);
        free_tree(root);
        if (st == ERR_DEPTH) {
            printf("line %d: error: %s\n", number, error_text(st));
            continue;
        }
        if (st != OK) {
            return st;
        }
        if (fprintf(out, "\n") < 0) {
            return ERR_WRITE;
        }
    }
    if (ferror(in)) {
        return ERR_READ;
    }
    return OK;
}

int main(int argc, char *argv[]){
    FILE *in;
    FILE *out;
    enum status st;
    if (argc != 3) {
        printf("Error: %s\n", error_text(ERR_ARGS));
        printf("Usage: %s input_file output_file\n", argv[0]);
        return 1;
    }
    if (strcmp(argv[1], argv[2]) == 0) {
        printf("Error: input and output files must be different\n");
        return 1;
    }
    in = fopen(argv[1], "r");
    if (in == NULL) {
        printf("Error: %s: %s\n", argv[1], error_text(ERR_OPEN));
        return 1;
    }
    out = fopen(argv[2], "w");
    if (out == NULL) {
        printf("Error: %s: %s\n", argv[2], error_text(ERR_OPEN));
        fclose(in);
        return 1;
    }
    st = process(in, out);
    fclose(in);
    fclose(out);
    if (st != OK) {
        printf("Error: %s\n", error_text(st));
        return 1;
    }
    return 0;
}