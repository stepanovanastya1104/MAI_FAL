#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define NUM_LEN 64
#define LINE_LEN 256

enum status {
    OK,
    ERR_NULL,
    ERR_ARGS,
    ERR_OPEN,
    ERR_FORMAT,
    ERR_TIME,
    ERR_DATA,
    ERR_MEMORY,
    ERR_EMPTY,
    ERR_INPUT
};

enum marker { M_START, M_MIDDLE, M_END };

struct stop {
    char number[NUM_LEN];
    double x;
    double y;
    long long arrive;
    long long depart;
    int marker;
    struct stop *next;
};

struct route {
    char number[NUM_LEN];
    struct stop *stops;
    struct route *next;
};

void free_stops(struct stop *p)
{
    struct stop *t;
    while (p != NULL) {
        t = p;
        p = p->next;
        free(t);
    }
}

void free_routes(struct route *r)
{
    struct route *t;
    while (r != NULL) {
        t = r;
        r = r->next;
        free_stops(t->stops);
        free(t);
    }
}

long long days_from_civil(int y, int m, int d)
{
    long long era;
    long long yoe;
    long long doy;
    long long doe;

    if (m <= 2) {
        y = y - 1;
    }
    era = (y >= 0 ? y : y - 399) / 400;
    yoe = y - era * 400;
    doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
    doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

enum status to_seconds(int d, int mo, int y, int h, int mi, int s, long long *out)
{
    int dim[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (out == NULL) {
        return ERR_NULL;
    }
    if (y < 1 || mo < 1 || mo > 12 || d < 1) {
        return ERR_TIME;
    }
    if ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0) {
        dim[1] = 29;
    }
    if (d > dim[mo - 1]) {
        return ERR_TIME;
    }
    if (h < 0 || h > 23 || mi < 0 || mi > 59 || s < 0 || s > 59) {
        return ERR_TIME;
    }
    *out = days_from_civil(y, mo, d) * 86400LL + h * 3600 + mi * 60 + s;
    return OK;
}

enum status parse_line(const char *line, struct stop *p)
{
    char num[NUM_LEN];
    char mk[16];
    int d1, m1, y1, h1, i1, s1;
    int d2, m2, y2, h2, i2, s2;
    enum status st;

    if (line == NULL || p == NULL) {
        return ERR_NULL;
    }
    if (sscanf(line, "%63s %d.%d.%d %d:%d:%d %d.%d.%d %d:%d:%d %15s",
               num, &d1, &m1, &y1, &h1, &i1, &s1,
               &d2, &m2, &y2, &h2, &i2, &s2, mk) != 14) {
        return ERR_FORMAT;
    }

    st = to_seconds(d1, m1, y1, h1, i1, s1, &p->arrive);
    if (st != OK) {
        return st;
    }
    st = to_seconds(d2, m2, y2, h2, i2, s2, &p->depart);
    if (st != OK) {
        return st;
    }
    if (p->depart < p->arrive) {
        return ERR_TIME;
    }

    if (strcmp(mk, "start") == 0) {
        p->marker = M_START;
    } else if (strcmp(mk, "middle") == 0) {
        p->marker = M_MIDDLE;
    } else if (strcmp(mk, "end") == 0) {
        p->marker = M_END;
    } else {
        return ERR_FORMAT;
    }

    strcpy(p->number, num);
    p->next = NULL;
    return OK;
}

void insert_sorted(struct stop **head, struct stop *p)
{
    struct stop **pp = head;
    int c;

    while (*pp != NULL) {
        c = strcmp((*pp)->number, p->number);
        if (c > 0 || (c == 0 && (*pp)->arrive > p->arrive)) {
            break;
        }
        pp = &(*pp)->next;
    }
    p->next = *pp;
    *pp = p;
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

enum status load_file(const char *path, struct stop **list)
{
    FILE *f;
    char line[LINE_LEN];
    struct stop *p;
    double x = 0.0;
    double y = 0.0;
    int have_coords = 0;
    enum status st = OK;

    if (path == NULL || list == NULL) {
        return ERR_NULL;
    }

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
        if (!have_coords) {
            if (sscanf(line, "%lf %lf", &x, &y) != 2) {
                st = ERR_FORMAT;
                break;
            }
            have_coords = 1;
            continue;
        }

        p = (struct stop *)malloc(sizeof(struct stop));
        if (p == NULL) {
            st = ERR_MEMORY;
            break;
        }
        st = parse_line(line, p);
        if (st != OK) {
            free(p);
            break;
        }
        p->x = x;
        p->y = y;
        insert_sorted(list, p);
    }

    if (st == OK && !have_coords) {
        st = ERR_FORMAT;
    }
    fclose(f);
    return st;
}

enum status build_routes(struct stop *sorted, struct route **out)
{
    struct route *head = NULL;
    struct route *tail = NULL;
    struct route *cur = NULL;
    struct route *r;
    struct stop *p;
    struct stop *last = NULL;
    enum status st = OK;

    if (out == NULL) {
        free_stops(sorted);
        return ERR_NULL;
    }

    while (sorted != NULL) {
        p = sorted;
        sorted = sorted->next;
        p->next = NULL;

        if (p->marker == M_START) {
            r = (struct route *)malloc(sizeof(struct route));
            if (r == NULL) {
                free(p);
                st = ERR_MEMORY;
                break;
            }
            strcpy(r->number, p->number);
            r->stops = NULL;
            r->next = NULL;
            if (tail == NULL) {
                head = r;
            } else {
                tail->next = r;
            }
            tail = r;
            cur = r;
            last = NULL;
        } else if (cur == NULL || strcmp(cur->number, p->number) != 0) {
            free(p);
            st = ERR_DATA;
            break;
        }

        if (last == NULL) {
            cur->stops = p;
        } else {
            last->next = p;
        }
        last = p;

        if (p->marker == M_END) {
            cur = NULL;
        }
    }

    if (st != OK) {
        free_stops(sorted);
        free_routes(head);
        return st;
    }
    *out = head;
    return OK;
}

double route_len(const struct route *r)
{
    const struct stop *p;
    double sum = 0.0;

    for (p = r->stops; p != NULL && p->next != NULL; p = p->next) {
        sum += hypot(p->next->x - p->x, p->next->y - p->y);
    }
    return sum;
}

double route_stay(const struct route *r)
{
    const struct stop *p;
    double sum = 0.0;

    for (p = r->stops; p != NULL; p = p->next) {
        sum += (double)(p->depart - p->arrive);
    }
    return sum;
}

double get_value(const struct route *all, const struct route *r, int query)
{
    const struct route *q;
    double sum = 0.0;

    if (query == 3) {
        return route_len(r);
    }
    for (q = all; q != NULL; q = q->next) {
        if (strcmp(q->number, r->number) != 0) {
            continue;
        }
        if (query == 1) {
            sum += 1.0;
        } else if (query == 2) {
            sum += route_len(q);
        } else {
            sum += route_stay(q);
        }
    }
    return sum;
}

int is_better(double cur, double best, int want_max, double eps)
{
    if (want_max) {
        return cur > best + eps;
    }
    return cur < best - eps;
}

enum status find_best(const struct route *routes, int query, int want_max,
                      double eps, char *number, double *value)
{
    const struct route *r;
    const struct stop *p;
    double cur;
    double best = 0.0;
    int found = 0;

    if (number == NULL || value == NULL) {
        return ERR_NULL;
    }
    if (query < 1 || query > 5 || eps < 0.0) {
        return ERR_ARGS;
    }

    for (r = routes; r != NULL; r = r->next) {
        if (query == 4) {
            for (p = r->stops; p != NULL; p = p->next) {
                cur = (double)(p->depart - p->arrive);
                if (!found || is_better(cur, best, want_max, eps)) {
                    best = cur;
                    strcpy(number, r->number);
                    found = 1;
                }
            }
        } else {
            cur = get_value(routes, r, query);
            if (!found || is_better(cur, best, want_max, eps)) {
                best = cur;
                strcpy(number, r->number);
                found = 1;
            }
        }
    }

    if (!found) {
        return ERR_EMPTY;
    }
    *value = best;
    return OK;
}

const char *error_text(enum status st)
{
    switch (st) {
    case OK:
        return "all ok";
    case ERR_NULL:
        return "null pointer";
    case ERR_ARGS:
        return "wrong arguments";
    case ERR_OPEN:
        return "can not open file";
    case ERR_FORMAT:
        return "wrong file format";
    case ERR_TIME:
        return "wrong date or time";
    case ERR_DATA:
        return "broken route data";
    case ERR_MEMORY:
        return "no memory";
    case ERR_EMPTY:
        return "no data";
    case ERR_INPUT:
        return "wrong input";
    default:
        return "unknown error";
    }
}

void print_menu(void)
{
    printf("\n1/2  - most/fewest routes\n");
    printf("3/4  - longest/shortest total path\n");
    printf("5/6  - longest/shortest route\n");
    printf("7/8  - longest/shortest stop\n");
    printf("9/10 - biggest/smallest downtime\n");
    printf("0    - exit\n> ");
}

enum status read_choice(int *choice)
{
    char line[64];
    char extra;

    if (choice == NULL) {
        return ERR_NULL;
    }
    if (fgets(line, sizeof(line), stdin) == NULL) {
        *choice = 0;
        return OK;
    }
    if (sscanf(line, "%d %c", choice, &extra) != 1) {
        return ERR_INPUT;
    }
    if (*choice < 0 || *choice > 10) {
        return ERR_INPUT;
    }
    return OK;
}

void print_result(int query, const char *number, double value)
{
    printf("Vehicle: %s\n", number);
    if (query == 1) {
        printf("Routes: %.0f\n", value);
    } else if (query == 2 || query == 3) {
        printf("Length: %.3f\n", value);
    } else {
        printf("Time: %.0f sec\n", value);
    }
}

int main(int argc, char *argv[])
{
    struct stop *list = NULL;
    struct route *routes = NULL;
    char number[NUM_LEN];
    double value = 0.0;
    const double eps = 1e-9;
    int i;
    int choice;
    int query;
    int want_max;
    enum status st;

    if (argc < 2) {
        printf("Error: %s\n", error_text(ERR_ARGS));
        printf("Usage: %s file1 [file2 ...]\n", argv[0]);
        return 1;
    }

    for (i = 1; i < argc; i++) {
        st = load_file(argv[i], &list);
        if (st != OK) {
            printf("%s: error: %s\n", argv[i], error_text(st));
            free_stops(list);
            return 1;
        }
    }

    st = build_routes(list, &routes);
    if (st != OK) {
        printf("Error: %s\n", error_text(st));
        return 1;
    }

    while (1) {
        print_menu();
        st = read_choice(&choice);
        if (st != OK) {
            printf("Error: %s\n", error_text(st));
            continue;
        }
        if (choice == 0) {
            break;
        }

        query = (choice + 1) / 2;
        want_max = (choice % 2 == 1);

        st = find_best(routes, query, want_max, eps, number, &value);
        if (st != OK) {
            printf("Error: %s\n", error_text(st));
        } else {
            print_result(query, number, value);
        }
    }

    free_routes(routes);
    return 0;
}