#include <stdio.h>
#include <stdlib.h>

typedef unsigned long long ull;

enum status {
    OK,
    ERR_NULL,
    ERR_ARGS,
    ERR_OPEN,
    ERR_READ,
    ERR_MEMORY
};

#define NODES 511
#define CODE_SIZE 258

struct node {
    ull weight;
    int left;
    int right;
    int parent;
};

struct heap {
    int *data;
    int size;
    const struct node *nodes;
};


void heap_push(struct heap *h, int idx) {
    int i = h->size;
    int p;
    h->size++;
    while (i > 0) {
        p = (i - 1) / 2;
        if (h->nodes[h->data[p]].weight <= h->nodes[idx].weight) {
            break;
        }
        h->data[i] = h->data[p];
        i = p;
    }
    h->data[i] = idx;
}

int heap_pop(struct heap *h) {
    int top = h->data[0];
    int last;
    int i = 0;
    int c;
    h->size--;
    last = h->data[h->size];
    if (h->size > 0) {
        while (2 * i + 1 < h->size) {
            c = 2 * i + 1;
            if (c + 1 < h->size && h->nodes[h->data[c + 1]].weight < h->nodes[h->data[c]].weight) {
                c = c + 1;
            }
            if (h->nodes[h->data[c]].weight >= h->nodes[last].weight) {
                break;
            }
            h->data[i] = h->data[c];
            i = c;
        }
        h->data[i] = last;
    }
    return top;
}

enum status count_freq(FILE *f, ull freq[256], ull *total) {
    unsigned char buf[4096];
    size_t got;
    size_t i;
    int j;
    if (f == NULL || freq == NULL || total == NULL) {
        return ERR_NULL;
    }
    for (j = 0; j < 256; j++) {
        freq[j] = 0;
    }
    *total = 0;
    while ((got = fread(buf, 1, sizeof(buf), f)) > 0) {
        for (i = 0; i < got; i++) {
            freq[buf[i]]++;
        }
        *total += got;
    }
    if (ferror(f)) {
        return ERR_READ;
    }
    return OK;
}

enum status build_tree(struct node *nodes, const ull freq[256], int *root) {
    struct heap h;
    int i;
    int a;
    int b;
    int next = 256;
    if (nodes == NULL || freq == NULL || root == NULL) {
        return ERR_NULL;
    }
    for (i = 0; i < NODES; i++) {
        nodes[i].weight = 0;
        nodes[i].left = -1;
        nodes[i].right = -1;
        nodes[i].parent = -1;
    }
    for (i = 0; i < 256; i++) {
        nodes[i].weight = freq[i];
    }
    h.data = (int *)malloc(256 * sizeof(int));
    if (h.data == NULL) {
        return ERR_MEMORY;
    }
    h.size = 0;
    h.nodes = nodes;
    for (i = 0; i < 256; i++) {
        if (freq[i] > 0) {
            heap_push(&h, i);
        }
    }
    if (h.size == 0) {
        *root = -1;
        free(h.data);
        return OK;
    }
    while (h.size > 1) {
        a = heap_pop(&h);
        b = heap_pop(&h);
        nodes[next].weight = nodes[a].weight + nodes[b].weight;
        nodes[next].left = a;
        nodes[next].right = b;
        nodes[a].parent = next;
        nodes[b].parent = next;
        heap_push(&h, next);
        next++;
    }
    *root = heap_pop(&h);
    free(h.data);
    return OK;
}

enum status make_code(const struct node *nodes, int leaf, char *code, int *len) {
    char tmp[CODE_SIZE];
    int n = 0;
    int cur = leaf;
    int p;
    int i;
    if (nodes == NULL || code == NULL || len == NULL) {
        return ERR_NULL;
    }
    if (leaf < 0 || leaf > 255) {
        return ERR_ARGS;
    }
    while (nodes[cur].parent != -1) {
        p = nodes[cur].parent;
        if (nodes[p].right == cur) {
            tmp[n] = '1';
        } else {
            tmp[n] = '0';
        }
        n++;
        cur = p;
    }
    if (n == 0) {
        tmp[0] = '0';
        n = 1;
    }
    for (i = 0; i < n; i++) {
        code[i] = tmp[n - 1 - i];
    }
    code[n] = '\0';
    *len = n;
    return OK;
}

enum status make_all_codes(const struct node *nodes, const ull freq[256], char codes[256][CODE_SIZE], int lens[256]) {
    int i;
    enum status st;
    if (nodes == NULL || freq == NULL || codes == NULL || lens == NULL) {
        return ERR_NULL;
    }
    for (i = 0; i < 256; i++) {
        codes[i][0] = '\0';
        lens[i] = 0;
        if (freq[i] > 0) {
            st = make_code(nodes, i, codes[i], &lens[i]);
            if (st != OK) {
                return st;
            }
        }
    }
    return OK;
}

enum status calc_sizes(const ull freq[256], const int lens[256], ull total, ull *bits, ull *bytes, double *saving) {
    ull b = 0;
    ull m;
    int i;
    if (freq == NULL || lens == NULL || bits == NULL || bytes == NULL || saving == NULL) {
        return ERR_NULL;
    }
    for (i = 0; i < 256; i++) {
        b += freq[i] * (ull)lens[i];
    }
    m = (b + 7) / 8;
    *bits = b;
    *bytes = m;
    if (total == 0) {
        *saving = 0.0;
    } else {
        *saving = 100.0 * (1.0 - (double)m / (double)total);
    }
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
    case ERR_MEMORY:
        return "no memory";
    default:
        return "unknown error";
    }
}

void print_table(const ull freq[256], const char codes[256][CODE_SIZE]) {
    int i;
    printf("Byte\tFreq\tCode\n");
    for (i = 0; i < 256; i++) {
        if (freq[i] > 0) {
            printf("%d\t%llu\t%s\n", i, freq[i], codes[i]);
        }
    }
}

void print_sizes(ull total, ull bits, ull bytes, double saving) {
    printf("File size: %llu bytes\n", total);
    printf("Encoded size: %llu bits\n", bits);
    printf("Encoded size: %llu bytes\n", bytes);
    printf("Saving: %.2f%%\n", saving);
}

int main(int argc, char *argv[]) {
    FILE *f;
    struct node *nodes;
    ull freq[256];
    ull total = 0;
    ull bits = 0;
    ull bytes = 0;
    double saving = 0.0;
    int lens[256];
    char codes[256][CODE_SIZE];
    int root = -1;
    enum status st;
    if (argc != 2) {
        printf("Error: %s\n", error_text(ERR_ARGS));
        printf("Usage: %s path_to_file\n", argv[0]);
        return 1;
    }
    f = fopen(argv[1], "rb");
    if (f == NULL) {
        printf("Error: %s\n", error_text(ERR_OPEN));
        return 1;
    }
    st = count_freq(f, freq, &total);
    fclose(f);
    if (st != OK) {
        printf("Error: %s\n", error_text(st));
        return 1;
    }
    nodes = (struct node *)malloc(NODES * sizeof(struct node));
    if (nodes == NULL) {
        printf("Error: %s\n", error_text(ERR_MEMORY));
        return 1;
    }
    st = build_tree(nodes, freq, &root);
    if (st == OK) {
        st = make_all_codes(nodes, freq, codes, lens);
    }
    if (st == OK) {
        st = calc_sizes(freq, lens, total, &bits, &bytes, &saving);
    }
    free(nodes);
    if (st != OK) {
        printf("Error: %s\n", error_text(st));
        return 1;
    }
    print_table(freq, (const char (*)[CODE_SIZE])codes);
    print_sizes(total, bits, bytes, saving);
    return 0;
}