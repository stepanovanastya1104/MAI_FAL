#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <math.h>
#include <time.h>

#define LINE 128
#define DEADLINE_DAYS 7

enum status {
    OK,
    ERR_NULL,
    ERR_MEMORY,
    ERR_INPUT,
    ERR_NOT_FOUND,
    ERR_EXISTS,
    ERR_EOF
};


typedef struct {
    char *data;
    int len;
} String;

enum status string_create(String *s, const char *src) {
    size_t n;
    char *p;
    if (s == NULL || src == NULL) {
        return ERR_NULL;
    }
    n = strlen(src);
    if (n >= INT_MAX) {
        return ERR_INPUT;
    }
    p = (char *)malloc(n + 1);
    if (p == NULL) {
        return ERR_MEMORY;
    }
    memcpy(p, src, n + 1);
    s->data = p;
    s->len = (int)n;
    return OK;
}

void string_destroy(String *s) {
    if (s == NULL) {
        return;
    }
    free(s->data);
    s->data = NULL;
    s->len = 0;
}

enum status string_compare(const String *a, const String *b, int *res) {
    int c;
    if (a == NULL || b == NULL || res == NULL || a->data == NULL || b->data == NULL) {
        return ERR_NULL;
    }
    if (a->len < b->len) {
        *res = -1;
    } else if (a->len > b->len) {
        *res = 1;
    } else {
        c = memcmp(a->data, b->data, (size_t)a->len);
        *res = (c < 0) ? -1 : (c > 0);
    }
    return OK;
}

enum status string_lex(const String *a, const String *b, int *res) {
    int c;
    if (a == NULL || b == NULL || res == NULL || a->data == NULL || b->data == NULL) {
        return ERR_NULL;
    }
    c = strcmp(a->data, b->data);
    *res = (c < 0) ? -1 : (c > 0);
    return OK;
}

enum status string_equal(const String *a, const String *b, int *equal) {
    int c;
    enum status st = string_lex(a, b, &c);
    if (st != OK || equal == NULL) {
        return st != OK ? st : ERR_NULL;
    }
    *equal = (c == 0);
    return OK;
}

enum status string_copy(String *dst, const String *src) {
    String tmp;
    enum status st;
    if (dst == NULL || src == NULL || src->data == NULL) {
        return ERR_NULL;
    }
    st = string_create(&tmp, src->data);
    if (st != OK) {
        return st;
    }
    string_destroy(dst);
    *dst = tmp;
    return OK;
}

enum status string_clone(String **dst, const String *src) {
    String *p;
    enum status st;
    if (dst == NULL || src == NULL || src->data == NULL) {
        return ERR_NULL;
    }
    p = (String *)malloc(sizeof(String));
    if (p == NULL) {
        return ERR_MEMORY;
    }
    st = string_create(p, src->data);
    if (st != OK) {
        free(p);
        return st;
    }
    *dst = p;
    return OK;
}

void string_delete(String *s) {
    string_destroy(s);
    free(s);
}

enum status string_concat(String *a, const String *b) {
    char *p;
    if (a == NULL || b == NULL || a->data == NULL || b->data == NULL) {
        return ERR_NULL;
    }
    if (a->len > INT_MAX - 1 - b->len) {
        return ERR_INPUT;
    }
    p = (char *)realloc(a->data, (size_t)a->len + (size_t)b->len + 1);
    if (p == NULL) {
        return ERR_MEMORY;
    }
    memcpy(p + a->len, b->data, (size_t)b->len + 1);
    a->data = p;
    a->len = a->len + b->len;
    return OK;
}

typedef struct {
    String city;
    String street;
    int house;
    String building;
    int flat;
    String index;
} Address;

typedef struct {
    Address to;
    double weight;
    String id;
    String created;
    String delivered;
    time_t created_t;
} Mail;

typedef struct {
    const Address *office;
    Mail *mails;
    int count;
    int cap;
} Post;

const char *error_text(enum status st) {
    switch (st) {
    case OK:
        return "all ok";
    case ERR_NULL:
        return "null pointer";
    case ERR_MEMORY:
        return "no memory";
    case ERR_INPUT:
        return "wrong input";
    case ERR_NOT_FOUND:
        return "mail not found";
    case ERR_EXISTS:
        return "mail with this id already exists";
    case ERR_EOF:
        return "end of input";
    default:
        return "unknown error";
    }
}

void address_free(Address *a) {
    string_destroy(&a->city);
    string_destroy(&a->street);
    string_destroy(&a->building);
    string_destroy(&a->index);
}

void mail_free(Mail *m) {
    address_free(&m->to);
    string_destroy(&m->id);
    string_destroy(&m->created);
    string_destroy(&m->delivered);
}

void post_free(Post *p) {
    int i;
    for (i = 0; i < p->count; i++) {
        mail_free(&p->mails[i]);
    }
    free(p->mails);
    p->mails = NULL;
    p->count = 0;
    p->cap = 0;
}


int all_digits(const char *s, int n) {
    int i;
    if ((int)strlen(s) != n) {
        return 0;
    }
    for (i = 0; i < n; i++) {
        if (s[i] < '0' || s[i] > '9') {
            return 0;
        }
    }
    return 1;
}

int two(const char *p) {
    return (p[0] - '0') * 10 + (p[1] - '0');
}

enum status parse_time(const char *s, time_t *out) {
    struct tm t;
    time_t r;
    int i;
    if (s == NULL || out == NULL) {
        return ERR_NULL;
    }
    if (strlen(s) != 19) {
        return ERR_INPUT;
    }
    for (i = 0; i < 19; i++) {
        if (i == 2 || i == 5 || i == 13 || i == 16) {
            if (s[i] != ':') {
                return ERR_INPUT;
            }
        } else if (i == 10) {
            if (s[i] != ' ') {
                return ERR_INPUT;
            }
        } else if (s[i] < '0' || s[i] > '9') {
            return ERR_INPUT;
        }
    }
    memset(&t, 0, sizeof(t));
    t.tm_mday = two(s);
    t.tm_mon = two(s + 3) - 1;
    t.tm_year = two(s + 6) * 100 + two(s + 8) - 1900;
    t.tm_hour = two(s + 11);
    t.tm_min = two(s + 14);
    t.tm_sec = two(s + 17);
    t.tm_isdst = -1;
    if (t.tm_year < 70) {
        return ERR_INPUT;
    }
    {
        struct tm c = t;
        r = mktime(&c);
        if (r == (time_t)-1 || c.tm_mday != t.tm_mday || c.tm_mon != t.tm_mon ||
            c.tm_year != t.tm_year || c.tm_hour != t.tm_hour ||
            c.tm_min != t.tm_min || c.tm_sec != t.tm_sec) {
            return ERR_INPUT;
        }
    }
    *out = r;
    return OK;
}


int mail_cmp(const Mail *a, const Mail *b) {
    int c = strcmp(a->to.index.data, b->to.index.data);
    if (c != 0) {
        return c;
    }
    return strcmp(a->id.data, b->id.data);
}

enum status post_add(Post *p, Mail *m) {
    Mail *tmp;
    int i;
    int pos;
    int eq;
    int newcap;
    enum status st;
    if (p == NULL || m == NULL) {
        return ERR_NULL;
    }
    for (i = 0; i < p->count; i++) {
        st = string_equal(&p->mails[i].id, &m->id, &eq);
        if (st != OK) {
            return st;
        }
        if (eq) {
            return ERR_EXISTS;
        }
    }
    if (p->count == p->cap) {
        newcap = (p->cap == 0) ? 4 : p->cap * 2;
        tmp = (Mail *)realloc(p->mails, (size_t)newcap * sizeof(Mail));
        if (tmp == NULL) {
            return ERR_MEMORY;
        }
        p->mails = tmp;
        p->cap = newcap;
    }
    pos = p->count;
    for (i = 0; i < p->count; i++) {
        if (mail_cmp(m, &p->mails[i]) < 0) {
            pos = i;
            break;
        }
    }
    memmove(&p->mails[pos + 1], &p->mails[pos], (size_t)(p->count - pos) * sizeof(Mail));
    p->mails[pos] = *m;
    p->count++;
    memset(m, 0, sizeof(Mail));
    return OK;
}

enum status post_find(const Post *p, const char *id, int *index) {
    int i;
    if (p == NULL || id == NULL || index == NULL) {
        return ERR_NULL;
    }
    if (!all_digits(id, 14)) {
        return ERR_INPUT;
    }
    for (i = 0; i < p->count; i++) {
        if (strcmp(p->mails[i].id.data, id) == 0) {
            *index = i;
            return OK;
        }
    }
    return ERR_NOT_FOUND;
}

enum status post_remove(Post *p, const char *id) {
    int i;
    enum status st = post_find(p, id, &i);
    if (st != OK) {
        return st;
    }
    mail_free(&p->mails[i]);
    memmove(&p->mails[i], &p->mails[i + 1], (size_t)(p->count - i - 1) * sizeof(Mail));
    p->count--;
    return OK;
}

int cmp_by_created(const void *a, const void *b){
    const Mail *x = *(const Mail *const *)a;
    const Mail *y = *(const Mail *const *)b;
    if (x->created_t < y->created_t) {
        return -1;
    }
    if (x->created_t > y->created_t) {
        return 1;
    }
    return 0;
}

enum status collect(const Post *p, int delivered, time_t now, double eps,
                    const Mail ***out, int *n) {
    const Mail **arr;
    int cnt = 0;
    int i;
    int is_deliv;
    int take;
    if (p == NULL || out == NULL || n == NULL || eps < 0.0) {
        return ERR_NULL;
    }
    *out = NULL;
    *n = 0;
    if (p->count == 0) {
        return OK;
    }
    arr = (const Mail **)malloc((size_t)p->count * sizeof(Mail *));
    if (arr == NULL) {
        return ERR_MEMORY;
    }
    for (i = 0; i < p->count; i++) {
        is_deliv = p->mails[i].delivered.len > 0;
        if (delivered) {
            take = is_deliv;
        } else {
            take = !is_deliv &&
                   difftime(now, p->mails[i].created_t) > DEADLINE_DAYS * 86400.0 + eps;
        }
        if (take) {
            arr[cnt] = &p->mails[i];
            cnt++;
        }
    }
    if (cnt == 0) {
        free(arr);
        return OK;
    }
    qsort(arr, (size_t)cnt, sizeof(Mail *), cmp_by_created);
    *out = arr;
    *n = cnt;
    return OK;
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
        len--;
        buf[len] = '\0';
    } else if (len == size - 1) {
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

enum status read_text(const char *prompt, String *out, int optional) {
    char line[LINE];
    enum status st = read_line(prompt, line, LINE);
    if (st != OK) {
        return st;
    }
    if (optional && strcmp(line, "-") == 0) {
        line[0] = '\0';
    } else if (line[0] == '\0') {
        return ERR_INPUT;
    }
    return string_create(out, line);
}

enum status read_digits(const char *prompt, int count, String *out) {
    char line[LINE];
    enum status st = read_line(prompt, line, LINE);
    if (st != OK) {
        return st;
    }
    if (!all_digits(line, count)) {
        return ERR_INPUT;
    }
    return string_create(out, line);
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

enum status read_weight(const char *prompt, double *out, double eps) {
    char line[LINE];
    char extra;
    double w;
    enum status st = read_line(prompt, line, LINE);
    if (st != OK) {
        return st;
    }
    if (sscanf(line, "%lf %c", &w, &extra) != 1 || !isfinite(w) || w < 0.0 - eps) {
        return ERR_INPUT;
    }
    *out = (w < 0.0) ? 0.0 : w;
    return OK;
}

enum status read_time(const char *prompt, String *out, time_t *t, int optional) {
    char line[LINE];
    enum status st = read_line(prompt, line, LINE);
    if (st != OK) {
        return st;
    }
    if (optional && strcmp(line, "-") == 0) {
        line[0] = '\0';
    } else {
        st = parse_time(line, t);
        if (st != OK) {
            return st;
        }
    }
    return string_create(out, line);
}

enum status read_address(Address *a) {
    enum status st = read_text("City: ", &a->city, 0);
    if (st == OK) {
        st = read_text("Street: ", &a->street, 0);
    }
    if (st == OK) {
        st = read_natural("House: ", &a->house);
    }
    if (st == OK) {
        st = read_text("Building (- if none): ", &a->building, 1);
    }
    if (st == OK) {
        st = read_natural("Flat: ", &a->flat);
    }
    if (st == OK) {
        st = read_digits("Index (6 digits): ", 6, &a->index);
    }
    return st;
}

enum status read_mail(Mail *m, double eps) {
    time_t delivered_t = 0;
    enum status st = read_address(&m->to);
    if (st == OK) {
        st = read_weight("Weight: ", &m->weight, eps);
    }
    if (st == OK) {
        st = read_digits("Id (14 digits): ", 14, &m->id);
    }
    if (st == OK) {
        st = read_time("Created (dd:MM:yyyy hh:mm:ss): ", &m->created, &m->created_t, 0);
    }
    if (st == OK) {
        st = read_time("Delivered (dd:MM:yyyy hh:mm:ss or -): ", &m->delivered,
                       &delivered_t, 1);
    }
    if (st == OK && m->delivered.len > 0 && delivered_t < m->created_t) {
        st = ERR_INPUT;   /* вручено раньше, чем создано */
    }
    return st;
}


void print_address(const Address *a) {
    printf("%s, %s, %s, house %d", a->index.data, a->city.data, a->street.data, a->house);
    if (a->building.len > 0) {
        printf(", building %s", a->building.data);
    }
    printf(", flat %d", a->flat);
}

void print_mail(const Mail *m) {
    printf("Mail %s\n  To: ", m->id.data);
    print_address(&m->to);
    printf("\n  Weight: %.3f\n  Created: %s\n", m->weight, m->created.data);
    if (m->delivered.len > 0) {
        printf("  Delivered: %s\n", m->delivered.data);
    } else {
        printf("  Not delivered\n");
    }
}

void print_menu(void) {
    printf("\n1 - add mail\n2 - remove mail by id\n3 - find mail by id\n");
    printf("4 - show all mails\n5 - show delivered mails\n");
    printf("6 - show mails with expired delivery time\n0 - exit\n");
}

void do_add(Post *p, double eps) {
    Mail m;
    enum status st;
    memset(&m, 0, sizeof(m));
    st = read_mail(&m, eps);
    if (st == OK) {
        st = post_add(p, &m);
    }
    mail_free(&m);
    printf(st == OK ? "Mail added\n" : "Error: %s\n", error_text(st));
}

void do_remove(Post *p) {
    char id[LINE];
    enum status st = read_line("Id: ", id, LINE);
    if (st == OK) {
        st = post_remove(p, id);
    }
    if (st == OK) {
        printf("Mail removed\n");
    } else {
        printf("Error: %s\n", error_text(st));
    }
}

void do_find(const Post *p) {
    char id[LINE];
    int i = 0;
    enum status st = read_line("Id: ", id, LINE);
    if (st == OK) {
        st = post_find(p, id, &i);
    }
    if (st == OK) {
        print_mail(&p->mails[i]);
    } else {
        printf("Error: %s\n", error_text(st));
    }
}

void do_list(const Post *p) {
    int i;
    printf("Post office: ");
    print_address(p->office);
    printf("\n");
    if (p->count == 0) {
        printf("No mails\n");
    }
    for (i = 0; i < p->count; i++) {
        print_mail(&p->mails[i]);
    }
}

void do_report(const Post *p, int delivered, double eps) {
    const Mail **arr = NULL;
    int n = 0;
    int i;
    enum status st = collect(p, delivered, time(NULL), eps, &arr, &n);
    if (st != OK) {
        printf("Error: %s\n", error_text(st));
        return;
    }
    if (n == 0) {
        printf("No mails\n");
    }
    for (i = 0; i < n; i++) {
        print_mail(arr[i]);
    }
    free(arr);
}

void demo_string(void) {
    String a = {NULL, 0};
    String b = {NULL, 0};
    String c = {NULL, 0};
    String *e = NULL;
    int ord = 0;
    int lex = 0;
    int eq = 0;
    enum status st;
    printf("=== String demo ===\n");
    st = string_create(&a, "hello");
    if (st == OK) {
        st = string_create(&b, "world!");
    }
    if (st == OK) {
        st = string_create(&c, "x");
    }
    if (st == OK) {
        st = string_compare(&a, &b, &ord);
    }
    if (st == OK) {
        st = string_lex(&a, &b, &lex);
    }
    if (st == OK) {
        st = string_equal(&a, &a, &eq);
    }
    if (st == OK) {
        printf("compare(hello, world!) = %d (by length)\n", ord);
        printf("lex(hello, world!) = %d\n", lex);
        printf("equal(hello, hello) = %d\n", eq);
        st = string_copy(&c, &a);
    }
    if (st == OK) {
        printf("copy: c = %s\n", c.data);
        st = string_clone(&e, &b);
    }
    if (st == OK) {
        printf("clone: e = %s\n", e->data);
        st = string_concat(&a, &b);
    }
    if (st == OK) {
        printf("concat: a = %s (len %d)\n", a.data, a.len);
    } else {
        printf("Demo error: %s\n", error_text(st));
    }
    string_destroy(&a);
    string_destroy(&b);
    string_destroy(&c);
    string_delete(e);
}

int main(void) {
    Address office;
    Post post;
    char line[LINE];
    const double eps = 1e-9;
    int choice;
    enum status st;
    demo_string();
    memset(&office, 0, sizeof(office));
    printf("\nEnter post office address:\n");
    st = read_address(&office);
    if (st != OK) {
        printf("Error: %s\n", error_text(st));
        address_free(&office);
        return 1;
    }
    post.office = &office;
    post.mails = NULL;
    post.count = 0;
    post.cap = 0;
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
            do_add(&post, eps);
            break;
        case 2:
            do_remove(&post);
            break;
        case 3:
            do_find(&post);
            break;
        case 4:
            do_list(&post);
            break;
        case 5:
            do_report(&post, 1, eps);
            break;
        default:
            do_report(&post, 0, eps);
            break;
        }
    }
    post_free(&post);
    address_free(&office);
    return 0;
}