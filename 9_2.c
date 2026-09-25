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
    UNDEFINED = 4,
    OVERFLOW = 5
} status_t;

void fill_random(int *arr, int n, int a, int b) {
    if (arr == NULL || n <= 0)
        return;
    for (int i = 0; i < n; ++i)
        arr[i] = a + rand() % (b - a + 1);
}

int x_in_b(const int *B, int size_b, int x) {
    if (B == NULL || size_b <= 0)
        return -1;
    int best_idx = 0;
    int best_diff = abs(B[0] - x);
    for (int j = 1; j < size_b; ++j) {
        int diff = abs(B[j] - x);
        if (diff < best_diff) {
            best_diff = diff;
            best_idx = j;
        }
    }
    return best_idx;
}

status_t build_c(const int *A, int size_a, const int *B, int size_b, int *C) {
    if (A == NULL || B == NULL || C == NULL)
        return INVALID_INPUT;
    if (size_a <= 0 || size_b <= 0)
        return INVALID_INPUT;
    for (int i = 0; i < size_a; ++i) {
        int j = x_in_b(B, size_b, A[i]);
        if (j < 0)
            return INVALID_INPUT;
        int a = A[i];
        int b = B[j];
        if ((b > 0 && a > INT_MAX - b) ||
            (b < 0 && a < INT_MIN - b))
            return OVERFLOW;
        C[i] = a + b;
    }
    return OK;
}

int main() {
    srand(time(NULL));
    int size_a = 10 + rand() % (10000 - 10 + 1);
    int size_b = 10 + rand() % (10000 - 10 + 1);
    printf("Size A: %d\n", size_a);
    printf("Size B: %d\n", size_b);
    int *A = malloc(size_a * sizeof(int));
    if (A == NULL) {
        printf("Memory error for A\n");
        return 1;
    }
    int *B = malloc(size_b * sizeof(int));
    if (B == NULL) {
        printf("Memory error for B\n");
        free(A);
        return 1;
    }
    int *C = malloc(size_a * sizeof(int));
    if (C == NULL) {
        printf("Memory error for C\n");
        free(A);
        free(B);
        return 1;
    }
    fill_random(A, size_a, -1000, 1000);
    fill_random(B, size_b, -1000, 1000);
    status_t st = build_c(A, size_a, B, size_b, C);
    if (st == OK) {
        printf("A:\n");
        for (int i = 0; i < size_a; ++i)
            printf("%d ", A[i]);
        printf("\n");
        printf("B:\n");
        for (int i = 0; i < size_b; ++i)
            printf("%d ", B[i]);
        printf("\n");
        printf("C:\n");
        for (int i = 0; i < size_a; ++i)
            printf("%d ", C[i]);
        printf("\n");
    }
    else if (st == OVERFLOW) {
        printf("Overflow detected\n");
    }
    else {
        printf("Build C failed\n");
    }
    free(A);
    free(B);
    free(C);
    return 0;
}