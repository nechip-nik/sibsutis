#include <stdio.h>
#include <limits.h>

#define N 5

void printOptimalParens(int bracket[N][N], int i, int j) {
    if (i == j) {
        printf("M%d", i + 1);
    } else {
        printf("(");
        printOptimalParens(bracket, i, bracket[i][j]);
        printOptimalParens(bracket, bracket[i][j] + 1, j);
        printf(")");
    }
}

void matrixChainOrder(int p[], int n) {
    int m[n][n];
    int bracket[n][n];

    for (int i = 0; i < n; i++) m[i][i] = 0;

    for (int L = 2; L <= n; L++) {
        for (int i = 0; i < n - L + 1; i++) {
            int j = i + L - 1;
            m[i][j] = INT_MAX;

            for (int k = i; k < j; k++) {
                int cost = m[i][k] + m[k+1][j] + p[i] * p[k+1] * p[j+1];
                if (cost < m[i][j]) {
                    m[i][j] = cost;
                    bracket[i][j] = k;
                }
            }
        }
    }

    printf("Минимальное количество операций: %d\n", m[0][n - 1]);
    printf("Оптимальная расстановка скобок: ");
    printOptimalParens(bracket, 0, n - 1);
    printf("\n");
}

int main() {
    int p[] = {10, 20, 5, 4, 30, 6};
    int n = 5;

    printf("Задание Б\n\n");
    matrixChainOrder(p, n);

    return 0;
}