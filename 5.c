#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINE 256
#define NAME 64
#define EXAMS 5

enum status { OK, ERR_OPEN, ERR_FORMAT, ERR_MEMORY, ERR_EMPTY, ERR_INPUT, ERR_EOF };

enum field { F_ID, F_SURNAME, F_NAME, F_GROUP };

typedef struct {
    int id;
    char name[NAME];
    char surname[NAME];
    char group[NAME];
    unsigned char *marks;
} Student;

typedef struct {
    Student *items;
    int count;
    int cap;
} Students;

const char *error_text(enum status st)
{
    switch (st) {
    case OK:
        return "all ok";
    case ERR_OPEN:
        return "can not open file";
    case ERR_FORMAT:
        return "wrong file format";
    case ERR_MEMORY:
        return "no memory";
    case ERR_EMPTY:
        return "no students";
    case ERR_INPUT:
        return "wrong input";
    default:
        return "unknown error";
    }
}

void students_free(Students *s)
{
    int i;

    for (i = 0; i < s->count; i++) {
        free(s->items[i].marks);
    }
    free(s->items);
    s->items = NULL;
    s->count = 0;
    s->cap = 0;
}

int is_digits(const char *s)
{
    int i;

    if (s[0] == '\0' || strlen(s) > 9) {
        return 0;
    }
    for (i = 0; s[i] != '\0'; i++) {
        if (s[i] < '0' || s[i] > '9') {
            return 0;
        }
    }
    return 1;
}

int is_latin(const char *s)
{
    int i;

    if (s[0] == '\0') {
        return 0;
    }
    for (i = 0; s[i] != '\0'; i++) {
        if (!((s[i] >= 'a' && s[i] <= 'z') || (s[i] >= 'A' && s[i] <= 'Z'))) {
            return 0;
        }
    }
    return 1;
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

enum status parse_line(const char *line, Student *st)
{
    char id[16];
    char extra;
    int m[EXAMS];
    int i;

    if (sscanf(line, "%15s %63s %63s %63s %d %d %d %d %d %c",
               id, st->name, st->surname, st->group,
               &m[0], &m[1], &m[2], &m[3], &m[4], &extra) != 9) {
        return ERR_FORMAT;
    }
    if (!is_digits(id) || !is_latin(st->name) || !is_latin(st->surname)) {
        return ERR_FORMAT;
    }
    for (i = 0; i < EXAMS; i++) {
        if (m[i] < 0 || m[i] > 255) {
            return ERR_FORMAT;
        }
    }
    st->id = atoi(id);
    st->marks = (unsigned char *)malloc(EXAMS);
    if (st->marks == NULL) {
        return ERR_MEMORY;
    }
    for (i = 0; i < EXAMS; i++) {
        st->marks[i] = (unsigned char)m[i];
    }
    return OK;
}

enum status students_add(Students *s, const Student *st)
{
    Student *tmp;
    int newcap;

    if (s->count == s->cap) {
        newcap = (s->cap == 0) ? 8 : s->cap * 2;
        tmp = (Student *)realloc(s->items, (size_t)newcap * sizeof(Student));
        if (tmp == NULL) {
            return ERR_MEMORY;
        }
        s->items = tmp;
        s->cap = newcap;
    }
    s->items[s->count] = *st;
    s->count++;
    return OK;
}

enum status load_file(const char *path, Students *out)
{
    FILE *f;
    char line[LINE];
    Student tmp;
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
        st = parse_line(line, &tmp);
        if (st != OK) {
            break;
        }
        st = students_add(out, &tmp);
        if (st != OK) {
            free(tmp.marks);
            break;
        }
    }
    fclose(f);
    if (st != OK) {
        students_free(out);
    }
    return st;
}

enum status find(const Students *s, int field, const char *key, int **out, int *n)
{
    int *arr;
    int cnt = 0;
    int ok;
    int id = 0;
    int i;

    *out = NULL;
    *n = 0;
    if (field == F_ID) {
        if (!is_digits(key)) {
            return ERR_INPUT;
        }
        id = atoi(key);
    }
    if (s->count == 0) {
        return OK;
    }
    arr = (int *)malloc((size_t)s->count * sizeof(int));
    if (arr == NULL) {
        return ERR_MEMORY;
    }
    for (i = 0; i < s->count; i++) {
        if (field == F_ID) {
            ok = s->items[i].id == id;
        } else if (field == F_SURNAME) {
            ok = strcmp(s->items[i].surname, key) == 0;
        } else if (field == F_NAME) {
            ok = strcmp(s->items[i].name, key) == 0;
        } else {
            ok = strcmp(s->items[i].group, key) == 0;
        }
        if (ok) {
            arr[cnt] = i;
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

double average(const Student *s)
{
    double sum = 0.0;
    int i;

    for (i = 0; i < EXAMS; i++) {
        sum += s->marks[i];
    }
    return sum / EXAMS;
}

enum status above_average(const Students *s, double eps, int **out, int *n)
{
    int *arr;
    double total = 0.0;
    int cnt = 0;
    int i;

    *out = NULL;
    *n = 0;
    if (s->count == 0) {
        return ERR_EMPTY;
    }
    for (i = 0; i < s->count; i++) {
        total += average(&s->items[i]);
    }
    total = total / s->count;

    arr = (int *)malloc((size_t)s->count * sizeof(int));
    if (arr == NULL) {
        return ERR_MEMORY;
    }
    for (i = 0; i < s->count; i++) {
        if (average(&s->items[i]) > total + eps) {
            arr[cnt] = i;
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

int cmp_id(const void *a, const void *b)
{
    const Student *x = (const Student *)a;
    const Student *y = (const Student *)b;

    return (x->id > y->id) - (x->id < y->id);
}

int cmp_surname(const void *a, const void *b)
{
    return strcmp(((const Student *)a)->surname, ((const Student *)b)->surname);
}

int cmp_name(const void *a, const void *b)
{
    return strcmp(((const Student *)a)->name, ((const Student *)b)->name);
}

int cmp_group(const void *a, const void *b)
{
    return strcmp(((const Student *)a)->group, ((const Student *)b)->group);
}

void sort_students(Students *s, int (*cmp)(const void *, const void *))
{
    if (s->count > 1) {
        qsort(s->items, (size_t)s->count, sizeof(Student), cmp);
    }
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

enum status read_key(const char *prompt, char *key, int size)
{
    enum status st = read_line(prompt, key, size);

    if (st == OK && key[0] == '\0') {
        return ERR_INPUT;
    }
    return st;
}

void print_student(const Student *s)
{
    int i;

    printf("id %d: %s %s, group %s, marks:", s->id, s->surname, s->name, s->group);
    for (i = 0; i < EXAMS; i++) {
        printf(" %d", s->marks[i]);
    }
    printf(", average %.2f\n", average(s));
}

void print_all(const Students *s)
{
    int i;

    if (s->count == 0) {
        printf("No students\n");
    }
    for (i = 0; i < s->count; i++) {
        print_student(&s->items[i]);
    }
}

void print_menu(void)
{
    printf("\n1 - find by id\n2 - find by surname\n3 - find by name\n4 - find by group\n");
    printf("5 - sort by id\n6 - sort by surname\n7 - sort by name\n8 - sort by group\n");
    printf("9 - show all\n10 - student by id to trace file\n");
    printf("11 - students above overall average to trace file\n0 - exit\n");
}

void do_find(const Students *s, int field)
{
    char key[LINE];
    int *idx = NULL;
    int n = 0;
    int i;
    enum status st = read_key("Value: ", key, LINE);

    if (st == OK) {
        st = find(s, field, key, &idx, &n);
    }
    if (st != OK) {
        printf("Error: %s\n", error_text(st));
        return;
    }
    if (n == 0) {
        printf("Nobody found\n");
    }
    for (i = 0; i < n; i++) {
        print_student(&s->items[idx[i]]);
    }
    free(idx);
}

void do_trace_id(const Students *s, FILE *trace)
{
    char key[LINE];
    int *idx = NULL;
    int n = 0;
    int i;
    enum status st = read_key("Id: ", key, LINE);

    if (st == OK) {
        st = find(s, F_ID, key, &idx, &n);
    }
    if (st != OK) {
        printf("Error: %s\n", error_text(st));
        return;
    }
    if (n == 0) {
        printf("Nobody found\n");
    }
    for (i = 0; i < n; i++) {
        fprintf(trace, "%s %s, group %s, average %.2f\n",
                s->items[idx[i]].surname, s->items[idx[i]].name,
                s->items[idx[i]].group, average(&s->items[idx[i]]));
    }
    fflush(trace);
    free(idx);
    if (n > 0) {
        printf("Written to trace file\n");
    }
}

void do_trace_above(const Students *s, FILE *trace, double eps)
{
    int *idx = NULL;
    int n = 0;
    int i;
    enum status st = above_average(s, eps, &idx, &n);

    if (st != OK) {
        printf("Error: %s\n", error_text(st));
        return;
    }
    fprintf(trace, "Students above the overall average:\n");
    for (i = 0; i < n; i++) {
        fprintf(trace, "%s %s\n", s->items[idx[i]].surname, s->items[idx[i]].name);
    }
    fflush(trace);
    free(idx);
    printf("Written to trace file: %d student(s)\n", n);
}

int main(int argc, char *argv[])
{
    Students students = {NULL, 0, 0};
    int (*cmps[4])(const void *, const void *) = {cmp_id, cmp_surname, cmp_name, cmp_group};
    const double eps = 1e-9;
    FILE *trace;
    char line[LINE];
    char extra;
    int choice;
    enum status st;

    if (argc != 3) {
        printf("Usage: %s students_file trace_file\n", argv[0]);
        return 1;
    }
    if (strcmp(argv[1], argv[2]) == 0) {
        printf("Error: files must be different\n");
        return 1;
    }

    st = load_file(argv[1], &students);
    if (st != OK) {
        printf("%s: error: %s\n", argv[1], error_text(st));
        return 1;
    }
    trace = fopen(argv[2], "w");
    if (trace == NULL) {
        printf("%s: error: %s\n", argv[2], error_text(ERR_OPEN));
        students_free(&students);
        return 1;
    }

    while (1) {
        print_menu();
        st = read_line("> ", line, LINE);
        if (st == ERR_EOF) {
            break;
        }
        if (st != OK || sscanf(line, "%d %c", &choice, &extra) != 1 ||
            choice < 0 || choice > 11) {
            printf("Error: %s\n", error_text(ERR_INPUT));
            continue;
        }
        if (choice == 0) {
            break;
        }
        if (choice <= 4) {
            do_find(&students, choice - 1);
        } else if (choice <= 8) {
            sort_students(&students, cmps[choice - 5]);
            print_all(&students);
        } else if (choice == 9) {
            print_all(&students);
        } else if (choice == 10) {
            do_trace_id(&students, trace);
        } else {
            do_trace_above(&students, trace, eps);
        }
    }

    fclose(trace);
    students_free(&students);
    return 0;
}