#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define LINE 256
#define NAME 64

enum status {
    OK,
    ERR_OPEN,
    ERR_WRITE,
    ERR_FORMAT,
    ERR_MEMORY,
    ERR_INPUT,
    ERR_NOT_FOUND,
    ERR_EOF
};

enum { C_SURNAME = 1, C_NAME = 2, C_PATR = 4, C_DATE = 8, C_GENDER = 16, C_INCOME = 32 };

enum { OP_ADD, OP_DELETE, OP_MODIFY };

typedef struct Liver {
    int id;
    char surname[NAME];
    char name[NAME];
    char patronymic[NAME];
    int day;
    int month;
    int year;
    char gender;
    double income;
    struct Liver *next;
} Liver;

typedef struct Op {
    int type;
    int id;
    Liver before;
    struct Op *next;
} Op;

typedef struct {
    Liver *head;
    Op *history;
    int ops;
    int next_id;
} Storage;

const char *error_text(enum status st)
{
    switch (st) {
    case OK:
        return "all ok";
    case ERR_OPEN:
        return "can not open file";
    case ERR_WRITE:
        return "can not write file";
    case ERR_FORMAT:
        return "wrong file format";
    case ERR_MEMORY:
        return "no memory";
    case ERR_INPUT:
        return "wrong input";
    case ERR_NOT_FOUND:
        return "resident not found";
    case ERR_EOF:
        return "end of input";
    default:
        return "unknown error";
    }
}

void free_list(Liver *p)
{
    Liver *t;
    while (p != NULL) {
        t = p;
        p = p->next;
        free(t);
    }
}

void free_history(Op *o)
{
    Op *t;
    while (o != NULL) {
        t = o;
        o = o->next;
        free(t);
    }
}

void storage_free(Storage *s)
{
    free_list(s->head);
    free_history(s->history);
    s->head = NULL;
    s->history = NULL;
    s->ops = 0;
}

int is_blank(const char *s)
{
    while (*s != '\0') {
        if (*s != ' ' && *s != '\t' && *s != '\n' && *s != '\r') {
            return 0;
        }
        s++;
    }
    return 1;
}

int is_latin(const char *s, int allow_empty)
{
    int i;

    if (s[0] == '\0') {
        return allow_empty;
    }
    for (i = 0; s[i] != '\0'; i++) {
        if (!((s[i] >= 'a' && s[i] <= 'z') || (s[i] >= 'A' && s[i] <= 'Z'))) {
            return 0;
        }
    }
    return 1;
}

int valid_date(int d, int m, int y)
{
    int dim[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (y < 1 || y > 9999 || m < 1 || m > 12 || d < 1) {
        return 0;
    }
    if ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0) {
        dim[1] = 29;
    }
    return d <= dim[m - 1];
}

int valid_liver(const Liver *l, double eps)
{
    return is_latin(l->surname, 0) && is_latin(l->name, 0) && is_latin(l->patronymic, 1) &&
           valid_date(l->day, l->month, l->year) &&
           (l->gender == 'M' || l->gender == 'W') &&
           isfinite(l->income) && l->income >= 0.0 - eps;
}

int date_key(const Liver *l)
{
    return l->year * 10000 + l->month * 100 + l->day;
}

double dabs(double x)
{
    return x < 0.0 ? -x : x;
}

void list_insert(Liver **head, Liver *p)
{
    Liver **pp = head;

    while (*pp != NULL && date_key(*pp) >= date_key(p)) {
        pp = &(*pp)->next;
    }
    p->next = *pp;
    *pp = p;
}

Liver *list_detach(Liver **head, int id)
{
    Liver **pp = head;
    Liver *p;

    while (*pp != NULL && (*pp)->id != id) {
        pp = &(*pp)->next;
    }
    p = *pp;
    if (p != NULL) {
        *pp = p->next;
        p->next = NULL;
    }
    return p;
}

const Liver *find_by_id(const Liver *head, int id)
{
    const Liver *p;

    for (p = head; p != NULL; p = p->next) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}

void copy_fields(Liver *dst, const Liver *src)
{
    int id = dst->id;
    Liver *next = dst->next;

    *dst = *src;
    dst->id = id;
    dst->next = next;
}

Op *new_op(int type, int id, const Liver *before)
{
    Op *o = (Op *)malloc(sizeof(Op));

    if (o == NULL) {
        return NULL;
    }
    memset(o, 0, sizeof(Op));
    o->type = type;
    o->id = id;
    if (before != NULL) {
        o->before = *before;
    }
    o->next = NULL;
    return o;
}

void push_op(Storage *s, Op *o)
{
    o->next = s->history;
    s->history = o;
    s->ops++;
}

enum status storage_add(Storage *s, const Liver *src)
{
    Liver *p;
    Op *o;

    p = (Liver *)malloc(sizeof(Liver));
    if (p == NULL) {
        return ERR_MEMORY;
    }
    *p = *src;
    p->id = s->next_id;
    o = new_op(OP_ADD, p->id, NULL);
    if (o == NULL) {
        free(p);
        return ERR_MEMORY;
    }
    s->next_id++;
    list_insert(&s->head, p);
    push_op(s, o);
    return OK;
}

enum status storage_remove(Storage *s, int id)
{
    const Liver *cur = find_by_id(s->head, id);
    Liver *p;
    Op *o;

    if (cur == NULL) {
        return ERR_NOT_FOUND;
    }
    o = new_op(OP_DELETE, id, cur);
    if (o == NULL) {
        return ERR_MEMORY;
    }
    p = list_detach(&s->head, id);
    free(p);
    push_op(s, o);
    return OK;
}

enum status storage_modify(Storage *s, int id, const Liver *src)
{
    const Liver *cur = find_by_id(s->head, id);
    Liver *p;
    Op *o;

    if (cur == NULL) {
        return ERR_NOT_FOUND;
    }
    o = new_op(OP_MODIFY, id, cur);
    if (o == NULL) {
        return ERR_MEMORY;
    }
    p = list_detach(&s->head, id);
    copy_fields(p, src);
    list_insert(&s->head, p);
    push_op(s, o);
    return OK;
}

enum status storage_undo(Storage *s, int *undone)
{
    int k = s->ops / 2;
    int i;
    Op *o;
    Liver *p;

    *undone = 0;
    if (k == 0) {
        return OK;
    }
    for (i = 0; i < k; i++) {
        o = s->history;
        if (o->type == OP_ADD) {
            free(list_detach(&s->head, o->id));
        } else if (o->type == OP_DELETE) {
            p = (Liver *)malloc(sizeof(Liver));
            if (p == NULL) {
                return ERR_MEMORY;
            }
            *p = o->before;
            list_insert(&s->head, p);
        } else {
            p = list_detach(&s->head, o->id);
            if (p != NULL) {
                copy_fields(p, &o->before);
                list_insert(&s->head, p);
            }
        }
        s->history = o->next;
        s->ops--;
        (*undone)++;
        free(o);
    }
    free_history(s->history);
    s->history = NULL;
    s->ops = 0;
    return OK;
}

enum status parse_line(const char *line, Liver *l, double eps)
{
    char extra;

    if (sscanf(line, "%63s %63s %63s %d.%d.%d %c %lf %c",
               l->surname, l->name, l->patronymic,
               &l->day, &l->month, &l->year, &l->gender, &l->income, &extra) != 8) {
        return ERR_FORMAT;
    }
    if (strcmp(l->patronymic, "-") == 0) {
        l->patronymic[0] = '\0';
    }
    if (!valid_liver(l, eps)) {
        return ERR_FORMAT;
    }
    return OK;
}

enum status load_file(const char *path, Storage *s, double eps)
{
    FILE *f;
    char line[LINE];
    Liver tmp;
    Liver *p;
    enum status st = OK;

    f = fopen(path, "r");
    if (f == NULL) {
        return ERR_OPEN;
    }
    while (fgets(line, sizeof(line), f) != NULL) {
        if (strchr(line, '\n') == NULL && !feof(f)) {
            st = ERR_FORMAT;
            break;
        }
        if (is_blank(line)) {
            continue;
        }
        memset(&tmp, 0, sizeof(tmp));
        st = parse_line(line, &tmp, eps);
        if (st != OK) {
            break;
        }
        p = (Liver *)malloc(sizeof(Liver));
        if (p == NULL) {
            st = ERR_MEMORY;
            break;
        }
        *p = tmp;
        p->id = s->next_id;
        s->next_id++;
        list_insert(&s->head, p);
    }
    fclose(f);
    if (st != OK) {
        free_list(s->head);
        s->head = NULL;
    }
    return st;
}

enum status save_file(const Liver *head, const char *path)
{
    FILE *f;
    const Liver *p;
    enum status st = OK;

    f = fopen(path, "w");
    if (f == NULL) {
        return ERR_OPEN;
    }
    for (p = head; p != NULL && st == OK; p = p->next) {
        if (fprintf(f, "%s %s %s %02d.%02d.%04d %c %.2f\n",
                    p->surname, p->name,
                    p->patronymic[0] == '\0' ? "-" : p->patronymic,
                    p->day, p->month, p->year, p->gender, p->income) < 0) {
            st = ERR_WRITE;
        }
    }
    if (fclose(f) != 0 && st == OK) {
        st = ERR_WRITE;
    }
    return st;
}

int match(const Liver *l, const Liver *c, int mask, double eps)
{
    if ((mask & C_SURNAME) && strcmp(l->surname, c->surname) != 0) {
        return 0;
    }
    if ((mask & C_NAME) && strcmp(l->name, c->name) != 0) {
        return 0;
    }
    if ((mask & C_PATR) && strcmp(l->patronymic, c->patronymic) != 0) {
        return 0;
    }
    if ((mask & C_DATE) && date_key(l) != date_key(c)) {
        return 0;
    }
    if ((mask & C_GENDER) && l->gender != c->gender) {
        return 0;
    }
    if ((mask & C_INCOME) && dabs(l->income - c->income) > eps) {
        return 0;
    }
    return 1;
}

enum status find_matches(const Liver *head, const Liver *c, int mask, double eps,
                         const Liver ***out, int *n)
{
    const Liver **arr;
    const Liver *p;
    int count = 0;
    int cnt = 0;

    *out = NULL;
    *n = 0;
    for (p = head; p != NULL; p = p->next) {
        count++;
    }
    if (count == 0) {
        return OK;
    }
    arr = (const Liver **)malloc((size_t)count * sizeof(Liver *));
    if (arr == NULL) {
        return ERR_MEMORY;
    }
    for (p = head; p != NULL; p = p->next) {
        if (match(p, c, mask, eps)) {
            arr[cnt] = p;
            cnt++;
        }
    }
    if (cnt == 0) {
        free(arr);
        return OK;
    }
    *out = arr;
    *n = cnt;
    return OK;
}

enum status read_line(const char *prompt, char *buf, int size)
{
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

enum status read_word(const char *prompt, char *dst)
{
    char line[LINE];
    enum status st = read_line(prompt, line, LINE);

    if (st != OK) {
        return st;
    }
    if (strlen(line) >= NAME) {
        return ERR_INPUT;
    }
    strcpy(dst, line);
    return OK;
}

enum status read_date(const char *prompt, Liver *l)
{
    char line[LINE];
    char extra;
    int d, m, y;
    enum status st = read_line(prompt, line, LINE);

    if (st != OK) {
        return st;
    }
    if (sscanf(line, "%d.%d.%d %c", &d, &m, &y, &extra) != 3 || !valid_date(d, m, y)) {
        return ERR_INPUT;
    }
    l->day = d;
    l->month = m;
    l->year = y;
    return OK;
}

enum status read_gender(const char *prompt, char *g)
{
    char line[LINE];
    enum status st = read_line(prompt, line, LINE);

    if (st != OK) {
        return st;
    }
    if (strlen(line) != 1 || (line[0] != 'M' && line[0] != 'W')) {
        return ERR_INPUT;
    }
    *g = line[0];
    return OK;
}

enum status read_income(const char *prompt, double *x)
{
    char line[LINE];
    char extra;
    enum status st = read_line(prompt, line, LINE);

    if (st != OK) {
        return st;
    }
    if (sscanf(line, "%lf %c", x, &extra) != 1) {
        return ERR_INPUT;
    }
    return OK;
}

enum status read_liver(Liver *l, double eps)
{
    enum status st;

    memset(l, 0, sizeof(Liver));
    st = read_word("Surname: ", l->surname);
    if (st == OK) {
        st = read_word("Name: ", l->name);
    }
    if (st == OK) {
        st = read_word("Patronymic (- if none): ", l->patronymic);
    }
    if (st == OK && strcmp(l->patronymic, "-") == 0) {
        l->patronymic[0] = '\0';
    }
    if (st == OK) {
        st = read_date("Birth date (dd.mm.yyyy): ", l);
    }
    if (st == OK) {
        st = read_gender("Gender (M/W): ", &l->gender);
    }
    if (st == OK) {
        st = read_income("Income: ", &l->income);
    }
    if (st == OK && !valid_liver(l, eps)) {
        st = ERR_INPUT;
    }
    return st;
}

enum status read_crit_text(const char *prompt, char *dst, int is_patr, int bit, int *mask)
{
    char line[LINE];
    enum status st = read_line(prompt, line, LINE);

    if (st != OK) {
        return st;
    }
    if (strcmp(line, "*") == 0) {
        return OK;
    }
    if (is_patr && strcmp(line, "-") == 0) {
        line[0] = '\0';
    } else if (strlen(line) >= NAME || !is_latin(line, 0)) {
        return ERR_INPUT;
    }
    strcpy(dst, line);
    *mask |= bit;
    return OK;
}

enum status read_criteria(Liver *c, int *mask)
{
    char line[LINE];
    char extra;
    int d, m, y;
    enum status st;

    memset(c, 0, sizeof(Liver));
    line[0] = '\0';
    *mask = 0;
    st = read_crit_text("Surname (* = any): ", c->surname, 0, C_SURNAME, mask);
    if (st == OK) {
        st = read_crit_text("Name (* = any): ", c->name, 0, C_NAME, mask);
    }
    if (st == OK) {
        st = read_crit_text("Patronymic (- = none, * = any): ", c->patronymic, 1, C_PATR, mask);
    }
    if (st == OK) {
        st = read_line("Birth date dd.mm.yyyy (* = any): ", line, LINE);
    }
    if (st == OK && strcmp(line, "*") != 0) {
        if (sscanf(line, "%d.%d.%d %c", &d, &m, &y, &extra) != 3 || !valid_date(d, m, y)) {
            st = ERR_INPUT;
        } else {
            c->day = d;
            c->month = m;
            c->year = y;
            *mask |= C_DATE;
        }
    }
    if (st == OK) {
        st = read_line("Gender M/W (* = any): ", line, LINE);
    }
    if (st == OK && strcmp(line, "*") != 0) {
        if (strlen(line) != 1 || (line[0] != 'M' && line[0] != 'W')) {
            st = ERR_INPUT;
        } else {
            c->gender = line[0];
            *mask |= C_GENDER;
        }
    }
    if (st == OK) {
        st = read_line("Income (* = any): ", line, LINE);
    }
    if (st == OK && strcmp(line, "*") != 0) {
        if (sscanf(line, "%lf %c", &c->income, &extra) != 1) {
            st = ERR_INPUT;
        } else {
            *mask |= C_INCOME;
        }
    }
    return st;
}

enum status read_id(int *id)
{
    char line[LINE];
    char extra;
    enum status st = read_line("Id: ", line, LINE);

    if (st != OK) {
        return st;
    }
    if (sscanf(line, "%d %c", id, &extra) != 1 || *id <= 0) {
        return ERR_INPUT;
    }
    return OK;
}

void print_liver(const Liver *l)
{
    printf("id %d: %s %s", l->id, l->surname, l->name);
    if (l->patronymic[0] != '\0') {
        printf(" %s", l->patronymic);
    }
    printf(", born %02d.%02d.%04d, %c, income %.2f\n",
           l->day, l->month, l->year, l->gender, l->income);
}

void print_menu(int ops)
{
    printf("\n1 - show all\n2 - search\n3 - add\n4 - change by id\n5 - delete by id\n");
    printf("6 - save to file\n7 - undo last half of modifications (now: %d)\n0 - exit\n", ops);
}

void do_list(const Storage *s)
{
    const Liver *p;

    if (s->head == NULL) {
        printf("No residents\n");
    }
    for (p = s->head; p != NULL; p = p->next) {
        print_liver(p);
    }
}

void do_search(const Storage *s, double eps)
{
    Liver c;
    int mask = 0;
    const Liver **arr = NULL;
    int n = 0;
    int i;
    enum status st = read_criteria(&c, &mask);

    if (st == OK) {
        st = find_matches(s->head, &c, mask, eps, &arr, &n);
    }
    if (st != OK) {
        printf("Error: %s\n", error_text(st));
        return;
    }
    if (n == 0) {
        printf("Nobody found\n");
    }
    for (i = 0; i < n; i++) {
        print_liver(arr[i]);
    }
    free(arr);
}

void do_add(Storage *s, double eps)
{
    Liver l;
    enum status st = read_liver(&l, eps);

    if (st == OK) {
        st = storage_add(s, &l);
    }
    if (st == OK) {
        printf("Resident added\n");
    } else {
        printf("Error: %s\n", error_text(st));
    }
}

void do_modify(Storage *s, double eps)
{
    Liver l;
    int id = 0;
    enum status st = read_id(&id);

    if (st == OK && find_by_id(s->head, id) == NULL) {
        st = ERR_NOT_FOUND;
    }
    if (st == OK) {
        st = read_liver(&l, eps);
    }
    if (st == OK) {
        st = storage_modify(s, id, &l);
    }
    if (st == OK) {
        printf("Resident changed\n");
    } else {
        printf("Error: %s\n", error_text(st));
    }
}

void do_delete(Storage *s)
{
    int id = 0;
    enum status st = read_id(&id);

    if (st == OK) {
        st = storage_remove(s, id);
    }
    if (st == OK) {
        printf("Resident deleted\n");
    } else {
        printf("Error: %s\n", error_text(st));
    }
}

void do_save(const Storage *s)
{
    char path[LINE];
    enum status st = read_line("File to save: ", path, LINE);

    if (st == OK && path[0] == '\0') {
        st = ERR_INPUT;
    }
    if (st == OK) {
        st = save_file(s->head, path);
    }
    if (st == OK) {
        printf("Saved\n");
    } else {
        printf("Error: %s\n", error_text(st));
    }
}

void do_undo(Storage *s)
{
    int undone = 0;
    enum status st = storage_undo(s, &undone);

    if (st != OK) {
        printf("Error: %s\n", error_text(st));
    } else {
        printf("Undone %d modification(s)\n", undone);
    }
}

int main(int argc, char *argv[])
{
    Storage s = {NULL, NULL, 0, 1};
    const double eps = 1e-9;
    char line[LINE];
    char extra;
    int choice;
    enum status st;

    if (argc != 2) {
        printf("Usage: %s residents_file\n", argv[0]);
        return 1;
    }

    st = load_file(argv[1], &s, eps);
    if (st != OK) {
        printf("%s: error: %s\n", argv[1], error_text(st));
        return 1;
    }

    while (1) {
        print_menu(s.ops);
        st = read_line("> ", line, LINE);
        if (st == ERR_EOF) {
            break;
        }
        if (st != OK || sscanf(line, "%d %c", &choice, &extra) != 1 ||
            choice < 0 || choice > 7) {
            printf("Error: %s\n", error_text(ERR_INPUT));
            continue;
        }
        if (choice == 0) {
            break;
        }
        switch (choice) {
        case 1:
            do_list(&s);
            break;
        case 2:
            do_search(&s, eps);
            break;
        case 3:
            do_add(&s, eps);
            break;
        case 4:
            do_modify(&s, eps);
            break;
        case 5:
            do_delete(&s);
            break;
        case 6:
            do_save(&s);
            break;
        default:
            do_undo(&s);
            break;
        }
    }

    storage_free(&s);
    return 0;
}