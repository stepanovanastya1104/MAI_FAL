#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

typedef enum {
    INVALID_INPUT = 0,
    OK = 1,
    INVALID_MEMORY = 2,
    OVERFLOW = 3,
    FILE_ERROR = 4,
    UNDEFINED = 5,
    DUPLICATE_ID = 6
} status_t;

typedef enum {
    FLAG_A,
    FLAG_D,
    FLAG_UNKNOWN
} flag_t;

typedef struct {
    unsigned int id;
    char *name;
    char *surname;
    double salary;
} Employee;

typedef struct {
    Employee *data;
    int size;
} EmployeeList;

status_t parse_flag(const char *s, flag_t *f) {
    if (s == NULL || f == NULL)
        return INVALID_INPUT;
    if (s[0] != '-' && s[0] != '/')
        return INVALID_INPUT;
    if (s[1] == '\0' || s[2] != '\0')
        return INVALID_INPUT;
    switch (s[1]) {
        case 'a': *f = FLAG_A;
            return OK;
        case 'd': *f = FLAG_D;
            return OK;
        default:  return INVALID_INPUT;
    }
}

int my_strlen(const char *s) {
    if (s == NULL)
        return 0;
    int len = 0;
    while (s[len] != '\0') ++len;
    return len;
}

int my_isalpha(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

int my_isdigit(char c) {
    return c >= '0' && c <= '9';
}

int my_strcmp(const char *a, const char *b) {
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i])
            return (unsigned char)a[i] - (unsigned char)b[i];
        ++i;
    }
    return (unsigned char)a[i] - (unsigned char)b[i];
}

status_t parse_uint(const char **p, const char *end, unsigned *out) {
    if (p == NULL || *p == NULL || out == NULL)
        return INVALID_INPUT;
    if (*p >= end)
        return INVALID_INPUT;
    unsigned k = 0;
    int any = 0;
    while (*p < end && my_isdigit(**p)) {
        any = 1;
        unsigned d = (unsigned)(**p - '0');
        if (k > (UINT_MAX - d) / 10)
            return OVERFLOW;
        k = k * 10 + d;
        ++(*p);
    }
    if (!any)
        return INVALID_INPUT;
    *out = k;
    return OK;
}

status_t parse_word(const char **p, const char *end, char **out) {
    if (p == NULL || *p == NULL || out == NULL)
        return INVALID_INPUT;
    if (*p >= end)
        return INVALID_INPUT;
    const char *start = *p;
    while (*p < end && my_isalpha(**p))
        ++(*p);
    int len = (int)(*p - start);
    if (len == 0)
        return INVALID_INPUT;
    char *word = malloc((len + 1) * sizeof(char));
    if (word == NULL)
        return INVALID_MEMORY;
    for (int i = 0; i < len; ++i)
        word[i] = start[i];
    word[len] = '\0';
    *out = word;
    return OK;
}

status_t parse_salary(const char **p, const char *end, double *out) {
    if (p == NULL || *p == NULL || out == NULL)
        return INVALID_INPUT;
    if (*p >= end)
        return INVALID_INPUT;
    double value = 0.0;
    int any = 0;
    while (*p < end && my_isdigit(**p)) {
        any = 1;
        value = value * 10.0 + (**p - '0');
        ++(*p);
    }
    if (*p < end && **p == '.') {
        ++(*p);
        double frac = 0.1;
        while (*p < end && my_isdigit(**p)) {
            any = 1;
            value += (**p - '0') * frac;
            frac *= 0.1;
            ++(*p);
        }
    }
    if (!any)
        return INVALID_INPUT;
    if (value < 0.0)
        return INVALID_INPUT;
    *out = value;
    return OK;
}

status_t read_line(FILE *f, char **line) {
    if (f == NULL || line == NULL)
        return INVALID_INPUT;
    int cap = 64;
    int len = 0;
    char *buf = malloc(cap * sizeof(char));
    if (buf == NULL)
        return INVALID_MEMORY;
    int ch;
    while ((ch = fgetc(f)) != EOF && ch != '\n') {
        if (len + 1 >= cap) {
            int new_cap = cap * 2;
            char *tmp = realloc(buf, new_cap * sizeof(char));
            if (tmp == NULL) {
                free(buf);
                return INVALID_MEMORY;
            }
            buf = tmp;
            cap = new_cap;
        }
        buf[len++] = (char)ch;
    }
    if (ch == EOF && len == 0) {
        free(buf);
        return UNDEFINED;
    }
    buf[len] = '\0';
    *line = buf;
    return OK;
}

status_t parse_employee(const char *line, Employee *emp) {
    if (line == NULL || emp == NULL)
        return INVALID_INPUT;
    const char *p = line;
    const char *end = line + my_strlen(line);
    while (p < end && (*p == ' ' || *p == '\t'))
        ++p;
    status_t st = parse_uint(&p, end, &emp->id);
    if (st != OK)
        return st;
    while (p < end && (*p == ' ' || *p == '\t'))
        ++p;
    st = parse_word(&p, end, &emp->name);
    if (st != OK)
        return st;
    while (p < end && (*p == ' ' || *p == '\t'))
        ++p;
    st = parse_word(&p, end, &emp->surname);
    if (st != OK) {
        free(emp->name);
        return st;
    }
    while (p < end && (*p == ' ' || *p == '\t'))
        ++p;
    st = parse_salary(&p, end, &emp->salary);
    if (st != OK) {
        free(emp->name);
        free(emp->surname);
        return st;
    }
    return OK;
}

status_t read_employees(FILE *f, EmployeeList *list) {
    if (f == NULL || list == NULL)
        return INVALID_INPUT;
    int cap = 16;
    int size = 0;
    Employee *arr = malloc(cap * sizeof(Employee));
    if (arr == NULL)
        return INVALID_MEMORY;
    char *line = NULL;
    while (1) {
        status_t st = read_line(f, &line);
        if (st == UNDEFINED)
            break;
        if (st != OK) {
            for (int i = 0; i < size; ++i) {
                free(arr[i].name);
                free(arr[i].surname);
            }
            free(arr);
            return st;
        }
        int only_space = 1;
        for (const char *c = line; *c != '\0'; ++c)
            if (*c != ' ' && *c != '\t') {
                only_space = 0;
                break;
            }
        if (only_space) {
            free(line);
            line = NULL;
            continue;
        }
        if (size >= cap) {
            int new_cap = cap * 2;
            Employee *tmp = realloc(arr, new_cap * sizeof(Employee));
            if (tmp == NULL) {
                for (int i = 0; i < size; ++i) {
                    free(arr[i].name);
                    free(arr[i].surname);
                }
                free(arr);
                free(line);
                return INVALID_MEMORY;
            }
            arr = tmp;
            cap = new_cap;
        }
        Employee emp = {0, NULL, NULL, 0.0};
        status_t st2 = parse_employee(line, &emp);
        free(line);
        line = NULL;
        if (st2 != OK) {
            for (int i = 0; i < size; ++i) {
                free(arr[i].name);
                free(arr[i].surname);
            }
            free(arr);
            return st2;
        }
        int dup = 0;
        for (int j = 0; j < size; ++j) {
            if (arr[j].id == emp.id) {
                dup = 1;
                break;
            }
        }
        if (dup) {
            free(emp.name);
            free(emp.surname);
            for (int i = 0; i < size; ++i) {
                free(arr[i].name);
                free(arr[i].surname);
            }
            free(arr);
            return DUPLICATE_ID;
        }
        arr[size++] = emp;
    }
    list->data = arr;
    list->size = size;
    return OK;
}

typedef struct {
    Employee *emp;
    int direction;
} SortItem;

int cmp_employees(const void *a, const void *b) {
    const SortItem *ia = a;
    const SortItem *ib = b;
    int dir = ia->direction;
    const Employee *ea = ia->emp;
    const Employee *eb = ib->emp;
    if (ea->salary < eb->salary)
        return -1 * dir;
    if (ea->salary > eb->salary)
        return  1 * dir;
    int c = my_strcmp(ea->surname, eb->surname);
    if (c != 0)
        return (c < 0 ? -1 : 1) * dir;
    c = my_strcmp(ea->name, eb->name);
    if (c != 0)
        return (c < 0 ? -1 : 1) * dir;
    if (ea->id < eb->id)
        return -1 * dir;
    if (ea->id > eb->id)
        return 1 * dir;
    return 0;
}

status_t write_employees(FILE *f, const Employee *arr, int size) {
    if (f == NULL || arr == NULL)
        return INVALID_INPUT;
    for (int i = 0; i < size; ++i)
        fprintf(f, "%u %s %s %.6f\n", arr[i].id, arr[i].name, arr[i].surname, arr[i].salary);
    return OK;
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        printf("Invalid number of arguments\n");
        return 1;
    }
    const char *in_path  = argv[1];
    const char *flag_str = argv[2];
    const char *out_path = argv[3];
    flag_t flag;
    status_t st = parse_flag(flag_str, &flag);
    if (st != OK) {
        printf("Invalid flag\n");
        return 1;
    }
    if (my_strcmp(in_path, out_path) == 0) {
        printf("Input and output files must be different\n");
        return 1;
    }
    FILE *fin = fopen(in_path, "r");
    if (fin == NULL) {
        printf("Cannot open input file\n");
        return 1;
    }
    FILE *fout = fopen(out_path, "w");
    if (fout == NULL) {
        printf("Cannot open output file\n");
        fclose(fin);
        return 1;
    }
    EmployeeList list = {NULL, 0};
    st = read_employees(fin, &list);
    fclose(fin);
    if (st != OK) {
        if (st == DUPLICATE_ID)
            printf("Duplicate employee id\n");
        else
            printf("Error reading file\n");
        fclose(fout);
        return 1;
    }
    SortItem *items = malloc(list.size * sizeof(SortItem));
    if (items == NULL && list.size > 0) {
        printf("Memory error\n");
        for (int i = 0; i < list.size; ++i) {
            free(list.data[i].name);
            free(list.data[i].surname);
        }
        free(list.data);
        fclose(fout);
        return 1;
    }
    int direction = (flag == FLAG_A) ? 1 : -1;
    for (int i = 0; i < list.size; ++i) {
        items[i].emp = &list.data[i];
        items[i].direction = direction;
    }
    if (list.size > 0)
        qsort(items, list.size, sizeof(SortItem), cmp_employees);
    for (int i = 0; i < list.size; ++i)
        fprintf(fout, "%u %s %s %.6f\n",
                items[i].emp->id,
                items[i].emp->name,
                items[i].emp->surname,
                items[i].emp->salary);
    for (int i = 0; i < list.size; ++i) {
        free(list.data[i].name);
        free(list.data[i].surname);
    }
    free(list.data);
    free(items);
    fclose(fout);
    return 0;
}