#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

enum status {
    OK,
    ERR_NULL,
    ERR_ARGS,
    ERR_OPEN,
    ERR_READ,
    ERR_WRITE,
    ERR_FORMAT,
    ERR_MEMORY,
    ERR_EMPTY,
    ERR_INPUT,
    ERR_EOF
};

#define LINE 256

struct node {
    char *word;
    unsigned long count;
    struct node *left;
    struct node *right;
};

void tree_free(struct node *root) {
    struct node *l;
    struct node *r;
    while (root != NULL) {
        if (root->left != NULL) {
            l = root->left;
            root->left = l->right;
            l->right = root;
            root = l;
        } else {
            r = root->right;
            free(root->word);
            free(root);
            root = r;
        }
    }
}

enum status tree_add(struct node **root, const char *word) {
    struct node **pp;
    struct node *n;
    size_t len;
    int c;
    if (root == NULL || word == NULL) {
        return ERR_NULL;
    }
    pp = root;
    while (*pp != NULL) {
        c = strcmp(word, (*pp)->word);
        if (c == 0) {
            (*pp)->count++;
            return OK;
        }
        pp = (c < 0) ? &(*pp)->left : &(*pp)->right;
    }
    n = (struct node *)malloc(sizeof(struct node));
    if (n == NULL) {
        return ERR_MEMORY;
    }
    len = strlen(word);
    n->word = (char *)malloc(len + 1);
    if (n->word == NULL) {
        free(n);
        return ERR_MEMORY;
    }
    memcpy(n->word, word, len + 1);
    n->count = 1;
    n->left = NULL;
    n->right = NULL;
    *pp = n;
    return OK;
}

enum status tree_count(const struct node *root, const char *word, unsigned long *count){
    int c;
    if (word == NULL || count == NULL) {
        return ERR_NULL;
    }
    while (root != NULL) {
        c = strcmp(word, root->word);
        if (c == 0) {
            *count = root->count;
            return OK;
        }
        root = (c < 0) ? root->left : root->right;
    }
    *count = 0;
    return OK;
}

int depth_rec(const struct node *t) {
    int l;
    int r;
    if (t == NULL) {
        return 0;
    }
    l = depth_rec(t->left);
    r = depth_rec(t->right);
    return 1 + (l > r ? l : r);
}

enum status tree_depth(const struct node *root, int *depth) {
    if (depth == NULL) {
        return ERR_NULL;
    }
    *depth = depth_rec(root);
    return OK;
}

int nodes_count(const struct node *t) {
    if (t == NULL) {
        return 0;
    }
    return 1 + nodes_count(t->left) + nodes_count(t->right);
}

void nodes_fill(const struct node *t, const struct node **arr, int *pos) {
    if (t == NULL) {
        return;
    }
    nodes_fill(t->left, arr, pos);
    arr[*pos] = t;
    (*pos)++;
    nodes_fill(t->right, arr, pos);
}

int cmp_freq(const void *a, const void *b) {
    const struct node *x = *(const struct node *const *)a;
    const struct node *y = *(const struct node *const *)b;
    if (x->count > y->count) {
        return -1;
    }
    if (x->count < y->count) {
        return 1;
    }
    return strcmp(x->word, y->word);
}


enum status words_sorted(const struct node *root, const struct node ***out, int *total) {
    const struct node **arr;
    int n;
    int pos = 0;
    if (out == NULL || total == NULL) {
        return ERR_NULL;
    }
    n = nodes_count(root);
    if (n == 0) {
        return ERR_EMPTY;
    }
    arr = (const struct node **)malloc((size_t)n * sizeof(struct node *));
    if (arr == NULL) {
        return ERR_MEMORY;
    }
    nodes_fill(root, arr, &pos);
    qsort(arr, (size_t)n, sizeof(struct node *), cmp_freq);
    *out = arr;
    *total = n;
    return OK;
}

enum status find_by_length(const struct node *const *arr, int total, int longest, const struct node **res) {
    int i;
    size_t len;
    size_t best_len;
    const struct node *best;
    if (arr == NULL || res == NULL) {
        return ERR_NULL;
    }
    if (total <= 0) {
        return ERR_EMPTY;
    }
    best = arr[0];
    best_len = strlen(best->word);
    for (i = 1; i < total; i++) {
        len = strlen(arr[i]->word);
        if ((longest && len > best_len) || (!longest && len < best_len)) {
            best = arr[i];
            best_len = len;
        }
    }
    *res = best;
    return OK;
}


enum status save_node(FILE *f, const struct node *t) {
    unsigned char mark;
    unsigned int len;
    enum status st;
    if (t == NULL) {
        mark = 0;
        if (fwrite(&mark, 1, 1, f) != 1) {
            return ERR_WRITE;
        }
        return OK;
    }
    if (strlen(t->word) > UINT_MAX) {
        return ERR_FORMAT;
    }
    len = (unsigned int)strlen(t->word);
    mark = 1;
    if (fwrite(&mark, 1, 1, f) != 1 ||
        fwrite(&t->count, sizeof(t->count), 1, f) != 1 ||
        fwrite(&len, sizeof(len), 1, f) != 1 ||
        fwrite(t->word, 1, len, f) != len) {
        return ERR_WRITE;
    }
    st = save_node(f, t->left);
    if (st != OK) {
        return st;
    }
    return save_node(f, t->right);
}

enum status tree_save(const struct node *root, const char *path) {
    FILE *f;
    enum status st;

    if (path == NULL) {
        return ERR_NULL;
    }
    f = fopen(path, "wb");
    if (f == NULL) {
        return ERR_OPEN;
    }
    st = save_node(f, root);
    if (fclose(f) != 0 && st == OK) {
        st = ERR_WRITE;
    }
    return st;
}

enum status load_node(FILE *f, struct node **out) {
    unsigned char mark;
    unsigned int len;
    struct node *n;
    enum status st;
    if (fread(&mark, 1, 1, f) != 1) {
        return ERR_FORMAT;
    }
    if (mark == 0) {
        *out = NULL;
        return OK;
    }
    if (mark != 1) {
        return ERR_FORMAT;
    }
    n = (struct node *)malloc(sizeof(struct node));
    if (n == NULL) {
        return ERR_MEMORY;
    }
    n->word = NULL;
    n->left = NULL;
    n->right = NULL;
    if (fread(&n->count, sizeof(n->count), 1, f) != 1 ||
        fread(&len, sizeof(len), 1, f) != 1 || len == 0) {
        free(n);
        return ERR_FORMAT;
    }
    n->word = (char *)malloc((size_t)len + 1);
    if (n->word == NULL) {
        free(n);
        return ERR_MEMORY;
    }
    if (fread(n->word, 1, len, f) != len) {
        tree_free(n);
        return ERR_FORMAT;
    }
    n->word[len] = '\0';
    st = load_node(f, &n->left);
    if (st == OK) {
        st = load_node(f, &n->right);
    }
    if (st != OK) {
        tree_free(n);
        return st;
    }
    *out = n;
    return OK;
}

enum status tree_load(const char *path, struct node **root) {
    FILE *f;
    struct node *t = NULL;
    enum status st;

    if (path == NULL || root == NULL) {
        return ERR_NULL;
    }
    f = fopen(path, "rb");
    if (f == NULL) {
        return ERR_OPEN;
    }
    st = load_node(f, &t);
    fclose(f);
    if (st != OK) {
        return st;
    }
    *root = t;
    return OK;
}

int tree_equal(const struct node *a, const struct node *b) {
    if (a == NULL || b == NULL) {
        return a == b;
    }
    return a->count == b->count && strcmp(a->word, b->word) == 0 && tree_equal(a->left, b->left) && tree_equal(a->right, b->right);
}


enum status read_file(const char *path, char **buf, size_t *size) {
    FILE *f;
    char *data = NULL;
    char *tmp;
    size_t len = 0;
    size_t cap = 0;
    size_t got;
    if (path == NULL || buf == NULL || size == NULL) {
        return ERR_NULL;
    }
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

enum status build_tree(char *text, size_t size, const char *seps, struct node **root) {
    unsigned char is_sep[256];
    struct node *t = NULL;
    size_t i;
    size_t start;
    enum status st;
    if (text == NULL || seps == NULL || root == NULL) {
        return ERR_NULL;
    }
    memset(is_sep, 0, sizeof(is_sep));
    is_sep['\n'] = 1;
    is_sep['\r'] = 1;
    for (i = 0; seps[i] != '\0'; i++) {
        is_sep[(unsigned char)seps[i]] = 1;
    }
    for (i = 0; i < size; i++) {
        if (is_sep[(unsigned char)text[i]]) {
            text[i] = '\0';
        }
    }
    i = 0;
    while (i < size) {
        if (text[i] == '\0') {
            i++;
            continue;
        }
        start = i;
        while (i < size && text[i] != '\0') {
            i++;
        }
        st = tree_add(&t, text + start);
        if (st != OK) {
            tree_free(t);
            return st;
        }
    }
    *root = t;
    return OK;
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
    case ERR_FORMAT:
        return "wrong file format";
    case ERR_MEMORY:
        return "no memory";
    case ERR_EMPTY:
        return "no words";
    case ERR_INPUT:
        return "wrong input";
    case ERR_EOF:
        return "end of input";
    default:
        return "unknown error";
    }
}

enum status read_line(const char *prompt, char *buf, int size) {
    int len;
    int c;
    printf("%s", prompt);
    if (fgets(buf, size, stdin) == NULL) {
        return ERR_EOF;
    }
    len = (int)strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
        len--;
    } else if (len == size - 1) {
        /* строка не влезла, выбрасываем остаток */
        c = getchar();
        while (c != '\n' && c != EOF) {
            c = getchar();
        }
        return ERR_INPUT;
    }
    if (len > 0 && buf[len - 1] == '\r') {
        buf[len - 1] = '\0';
    }
    return OK;
}

enum status read_natural(const char *prompt, int *out) {
    char line[LINE];
    int v = 0;
    int i;
    enum status st = read_line(prompt, line, LINE);
    if (st != OK) {
        return st;
    }
    if (line[0] == '\0' || strlen(line) > 9) {
        return ERR_INPUT;
    }
    for (i = 0; line[i] != '\0'; i++) {
        if (line[i] < '0' || line[i] > '9') {
            return ERR_INPUT;
        }
        v = v * 10 + (line[i] - '0');
    }
    if (v == 0) {
        return ERR_INPUT;
    }
    *out = v;
    return OK;
}

void print_menu(void) {
    printf("\n1 - how many times a word occurs\n");
    printf("2 - top n most frequent words\n");
    printf("3 - longest and shortest word\n");
    printf("4 - depth of the tree\n");
    printf("5 - save tree to file\n");
    printf("6 - load tree from file and compare with current\n");
    printf("0 - exit\n");
}


void do_count(const struct node *root) {
    char word[LINE];
    unsigned long cnt = 0;
    enum status st = read_line("Word: ", word, LINE);
    if (st == OK && word[0] == '\0') {
        st = ERR_INPUT;
    }
    if (st == OK) {
        st = tree_count(root, word, &cnt);
    }
    if (st != OK) {
        printf("Error: %s\n", error_text(st));
    } else {
        printf("\"%s\" occurs %lu time(s)\n", word, cnt);
    }
}

void do_top(const struct node *root) {
    const struct node **arr = NULL;
    int total = 0;
    int n = 0;
    int i;
    enum status st = read_natural("n: ", &n);

    if (st == OK) {
        st = words_sorted(root, &arr, &total);
    }
    if (st != OK) {
        printf("Error: %s\n", error_text(st));
        return;
    }
    for (i = 0; i < n && i < total; i++) {
        printf("%d. %s - %lu\n", i + 1, arr[i]->word, arr[i]->count);
    }
    free(arr);
}

void do_extreme(const struct node *root) {
    const struct node **arr = NULL;
    const struct node *longest = NULL;
    const struct node *shortest = NULL;
    int total = 0;
    enum status st = words_sorted(root, &arr, &total);

    if (st == OK) {
        st = find_by_length((const struct node *const *)arr, total, 1, &longest);
    }
    if (st == OK) {
        st = find_by_length((const struct node *const *)arr, total, 0, &shortest);
    }
    if (st != OK) {
        printf("Error: %s\n", error_text(st));
    } else {
        printf("Longest: %s (%zu)\n", longest->word, strlen(longest->word));
        printf("Shortest: %s (%zu)\n", shortest->word, strlen(shortest->word));
    }
    free(arr);
}

void do_depth(const struct node *root) {
    int d = 0;
    enum status st = tree_depth(root, &d);
    if (st != OK) {
        printf("Error: %s\n", error_text(st));
    } else {
        printf("Depth: %d\n", d);
    }
}

void do_save(const struct node *root) {
    char path[LINE];
    enum status st = read_line("File to save: ", path, LINE);

    if (st == OK && path[0] == '\0') {
        st = ERR_INPUT;
    }
    if (st == OK) {
        st = tree_save(root, path);
    }
    if (st != OK) {
        printf("Error: %s\n", error_text(st));
    } else {
        printf("Tree saved\n");
    }
}

void do_load(const struct node *root) {
    char path[LINE];
    struct node *copy = NULL;
    int d = 0;
    enum status st = read_line("File to load: ", path, LINE);

    if (st == OK && path[0] == '\0') {
        st = ERR_INPUT;
    }
    if (st == OK) {
        st = tree_load(path, &copy);
    }
    if (st != OK) {
        printf("Error: %s\n", error_text(st));
        return;
    }
    tree_depth(copy, &d);
    printf("Loaded tree depth: %d\n", d);
    printf("Same as current tree: %s\n", tree_equal(root, copy) ? "yes" : "no");
    tree_free(copy);
}

int main(int argc, char *argv[]) {
    struct node *root = NULL;
    char *text = NULL;
    char seps[LINE];
    char line[LINE];
    size_t size = 0;
    int i;
    int choice;
    enum status st;
    if (argc < 3 || argc - 2 >= LINE) {
        printf("Error: %s\n", error_text(ERR_ARGS));
        printf("Usage: %s file separator1 [separator2 ...]\n", argv[0]);
        return 1;
    }
    for (i = 2; i < argc; i++) {
        if (strlen(argv[i]) != 1) {
            printf("Error: separator must be one character: %s\n", argv[i]);
            return 1;
        }
        seps[i - 2] = argv[i][0];
    }
    seps[argc - 2] = '\0';
    st = read_file(argv[1], &text, &size);
    if (st != OK) {
        printf("Error: %s: %s\n", argv[1], error_text(st));
        return 1;
    }
    st = build_tree(text, size, seps, &root);
    free(text);
    if (st != OK) {
        printf("Error: %s\n", error_text(st));
        return 1;
    }
    while (1) {
        print_menu();
        st = read_line("> ", line, LINE);
        if (st == ERR_EOF) {
            break;
        }
        if (st != OK || strlen(line) != 1 || line[0] < '0' || line[0] > '6') {
            printf("Error: %s\n", error_text(ERR_INPUT));
            continue;
        }
        choice = line[0] - '0';
        if (choice == 0) {
            break;
        }
        switch (choice) {
        case 1:
            do_count(root);
            break;
        case 2:
            do_top(root);
            break;
        case 3:
            do_extreme(root);
            break;
        case 4:
            do_depth(root);
            break;
        case 5:
            do_save(root);
            break;
        default:
            do_load(root);
            break;
        }
    }
    tree_free(root);
    return 0;
}