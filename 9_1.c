#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <time.h>

typedef enum {
    INVALID_INPUT = 0,
    OK = 1,
    INVALID_MEMORY = 2,
    ZERO_ERROR = 3,
    EPS_TOO_BIG = 4,
    EPS_TOO_SMALL = 5,
    UNDEFINED = 6,
    OVERFLOW = 7
} status_t;

status_t validate_int(const char *s, int *n) {
    if ((s == NULL || n == NULL) || (*s == '\0'))
        return INVALID_INPUT;
    int k = 0, fl = 1;
    const char *c = s;
    while (*c != '\0') {
        if (*c == '-' && c == s) {
            ++c;
            fl = -1;
            continue;
        }
        if (*c < '0' || *c > '9')
            return INVALID_INPUT;
        if (k > (INT_MAX - (*c - '0')) / 10)
            return OVERFLOW;
        k = k * 10 + (*c - '0');
        ++c;
    }
    *n = k * fl;
    return OK;
}

void fill_random(int *arr, int n, int a, int b) {
    if (arr == NULL || n <= 0)
        return;
    for (int i = 0; i < n; ++i) {
        arr[i] = a + rand() % (b - a + 1);
    }
}

void swap_min_max(int *arr, int n) {
    if (arr == NULL || n <= 1)
        return;
    int min_idx = 0;
    int max_idx = 0;
    for (int i = 1; i < n; ++i) {
        if (arr[i] < arr[min_idx])
            min_idx = i;
        if (arr[i] > arr[max_idx])
            max_idx = i;
    }
    if (min_idx != max_idx) {
        int tmp = arr[min_idx];
        arr[min_idx] = arr[max_idx];
        arr[max_idx] = tmp;
    }
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Invalid number of arguments\n");
        return 1;
    }
    int a, b, N = 20;
    status_t st = validate_int(argv[1], &a);
    if (st != OK) {
        printf("Invalid a\n");
        return 1;
    }
    st = validate_int(argv[2], &b);
    if (st != OK) {
        printf("Invalid b\n");
        return 1;
    }
    if (a > b) {
        printf("a must be <= b\n");
        return 1;
    }
    int arr[N];
    srand(time(NULL));
    fill_random(arr, N, a, b);
    printf("Before:\n");
    for (int i = 0; i < N; ++i)
        printf("%d ", arr[i]);
    printf("\n");
    swap_min_max(arr, N);
    printf("After:\n");
    for (int i = 0; i < N; ++i)
        printf("%d ", arr[i]);
    return 0;
}