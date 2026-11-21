#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum status {
    OK,
    ERR_NULL,
    ERR_ARGS,
    ERR_INPUT,
    ERR_BAD_ID,
    ERR_SAME_ID,
    ERR_BAD_TIME,
    ERR_MEMORY
};

struct talk {
    int id;
    int start;
    int finish;
};

enum status parse_time(const char *s, int *minutes) {
    int h;
    int m;
    if (s == NULL || minutes == NULL) {
        return ERR_NULL;
    }
    if (strlen(s) != 5) {
        return ERR_BAD_TIME;
    }
    if (s[0] < '0' || s[0] > '9' || s[1] < '0' || s[1] > '9' || s[2] != ':' || s[3] < '0' || s[3] > '9' || s[4] < '0' || s[4] > '9') {
        return ERR_BAD_TIME;
    }
    h = (s[0] - '0') * 10 + (s[1] - '0');
    m = (s[3] - '0') * 10 + (s[4] - '0');
    if (h > 23 || m > 59) {
        return ERR_BAD_TIME;
    }
    *minutes = h * 60 + m;
    return OK;
}

int cmp_finish(const void *a, const void *b) {
    const struct talk *x = (const struct talk *)a;
    const struct talk *y = (const struct talk *)b;
    if (x->finish < y->finish) {
        return -1;
    }
    if (x->finish > y->finish) {
        return 1;
    }
    return 0;
}

enum status max_talks(const struct talk *arr, int n, int k, int *result) {
    struct talk *sorted;
    int *rooms;
    int i;
    int j;
    int best;
    int count = 0;
    if (arr == NULL || result == NULL) {
        return ERR_NULL;
    }
    if (n <= 0 || k <= 0) {
        return ERR_ARGS;
    }
    if (k > n) {
        k = n;
    }
    sorted = (struct talk *)malloc((size_t)n * sizeof(struct talk));
    if (sorted == NULL) {
        return ERR_MEMORY;
    }
    rooms = (int *)malloc((size_t)k * sizeof(int));
    if (rooms == NULL) {
        free(sorted);
        return ERR_MEMORY;
    }
    for (i = 0; i < n; i++) {
        sorted[i] = arr[i];
    }
    qsort(sorted, (size_t)n, sizeof(struct talk), cmp_finish);
    for (j = 0; j < k; j++) {
        rooms[j] = 0;
    }
    for (i = 0; i < n; i++) {
        best = -1;
        for (j = 0; j < k; j++) {
            if (rooms[j] <= sorted[i].start) {
                if (best == -1 || rooms[j] > rooms[best]) {
                    best = j;
                }
            }
        }
        if (best != -1) {
            rooms[best] = sorted[i].finish;
            count++;
        }
    }
    free(rooms);
    free(sorted);
    *result = count;
    return OK;
}

enum status read_input(FILE *in, struct talk **arr, int *n, int *k) {
    struct talk *tmp;
    char s1[32];
    char s2[32];
    int i;
    int j;
    int cnt;
    int rooms;
    enum status st;
    if (in == NULL || arr == NULL || n == NULL || k == NULL) {
        return ERR_NULL;
    }
    if (fscanf(in, "%d %d", &cnt, &rooms) != 2) {
        return ERR_INPUT;
    }
    if (cnt <= 0 || rooms <= 0) {
        return ERR_ARGS;
    }
    if ((size_t)cnt > ((size_t)-1) / sizeof(struct talk)) {
        return ERR_MEMORY;
    }
    tmp = (struct talk *)malloc((size_t)cnt * sizeof(struct talk));
    if (tmp == NULL) {
        return ERR_MEMORY;
    }
    for (i = 0; i < cnt; i++) {
        if (fscanf(in, "%d %31s %31s", &tmp[i].id, s1, s2) != 3) {
            free(tmp);
            return ERR_INPUT;
        }
        if (tmp[i].id <= 0) {
            free(tmp);
            return ERR_BAD_ID;
        }
        for (j = 0; j < i; j++) {
            if (tmp[j].id == tmp[i].id) {
                free(tmp);
                return ERR_SAME_ID;
            }
        }
        st = parse_time(s1, &tmp[i].start);
        if (st != OK) {
            free(tmp);
            return st;
        }
        st = parse_time(s2, &tmp[i].finish);
        if (st != OK) {
            free(tmp);
            return st;
        }
        if (tmp[i].start >= tmp[i].finish) {
            free(tmp);
            return ERR_BAD_TIME;
        }
    }
    *arr = tmp;
    *n = cnt;
    *k = rooms;
    return OK;
}

const char *error_text(enum status st) {
    switch (st) {
    case OK:
        return "all ok";
    case ERR_NULL:
        return "null pointer";
    case ERR_ARGS:
        return "n and k must be positive";
    case ERR_INPUT:
        return "wrong input format";
    case ERR_BAD_ID:
        return "id must be positive";
    case ERR_SAME_ID:
        return "id must be unique";
    case ERR_BAD_TIME:
        return "wrong time, need HH:MM and start < finish";
    case ERR_MEMORY:
        return "no memory";
    default:
        return "unknown error";
    }
}

int main() {
    struct talk *talks = NULL;
    int n = 0;
    int k = 0;
    int answer = 0;
    enum status st;
    st = read_input(stdin, &talks, &n, &k);
    if (st != OK) {
        printf("Error: %s\n", error_text(st));
        return 1;
    }
    st = max_talks(talks, n, k, &answer);
    free(talks);
    if (st != OK) {
        printf("Error: %s\n", error_text(st));
        return 1;
    }
    printf("%d\n", answer);
    return 0;
}