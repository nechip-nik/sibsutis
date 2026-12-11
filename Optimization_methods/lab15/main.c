#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>

#define MAX_V 100

// ---------- Структура графа ----------
typedef struct {
    int adj[MAX_V][MAX_V];
    int n;
} Graph;

// ---------- Очередь для BFS ----------
typedef struct {
    int data[MAX_V];
    int head, tail;
} Queue;

void initQueue(Queue *q) { q->head = 0; q->tail = 0; }
bool isEmpty(Queue *q) { return q->head == q->tail; }
void enqueue(Queue *q, int v) { q->data[q->tail++] = v; }
int dequeue(Queue *q) { return q->data[q->head++]; }

// ---------- Чтение матрицы смежности ----------
int readMatrix(const char *filename, int matrix[MAX_V][MAX_V]) {
    FILE *f = fopen(filename, "r");
    if (!f) { perror("Не удалось открыть файл"); return -1; }
    int n = 0;
    char line[4096];
    while (fgets(line, sizeof(line), f)) {
        int col = 0;
        char *p = line;
        while (*p) {
            while (*p == ' ' || *p == '\t') p++;
            if (*p == '\n' || *p == '\0') break;
            matrix[n][col++] = (int)strtol(p, &p, 10);
        }
        n++;
    }
    fclose(f);
    return n;
}

// ---------- Восстановление пути ----------
void printPath(int parent[], int v) {
    if (parent[v] == -1) { printf("%d", v); return; }
    printPath(parent, parent[v]);
    printf(" -> %d", v);
}

// ---------- BFS из одной вершины ----------
// Возвращает: dist[] — расстояния, parent[] — предки, order[] — порядок обхода
void bfs(Graph *g, int src, int dist[], int parent[], int order[], int *order_len) {
    bool visited[MAX_V] = {false};
    Queue q;
    initQueue(&q);

    for (int i = 0; i < g->n; i++) { dist[i] = -1; parent[i] = -1; }

    dist[src] = 0;
    visited[src] = true;
    enqueue(&q, src);
    *order_len = 0;

    while (!isEmpty(&q)) {
        int u = dequeue(&q);
        order[(*order_len)++] = u;

        for (int v = 0; v < g->n; v++) {
            if (g->adj[u][v] > 0 && !visited[v]) {
                visited[v] = true;
                dist[v] = dist[u] + 1;
                parent[v] = u;
                enqueue(&q, v);
            }
        }
    }
}

// ---------- Поиск компонент связности (для неориентированного графа) ----------
int connectedComponents(Graph *g) {
    bool visited[MAX_V] = {false};
    int comp = 0;

    for (int s = 0; s < g->n; s++) {
        if (visited[s]) continue;
        comp++;
        printf("Компонента %d: ", comp);

        Queue q;
        initQueue(&q);
        visited[s] = true;
        enqueue(&q, s);

        while (!isEmpty(&q)) {
            int u = dequeue(&q);
            printf("%d ", u);
            for (int v = 0; v < g->n; v++) {
                if (g->adj[u][v] > 0 && !visited[v]) {
                    visited[v] = true;
                    enqueue(&q, v);
                }
            }
        }
        printf("\n");
    }
    return comp;
}

// ---------- main ----------
int main(void) {
    int matrix[MAX_V][MAX_V];
    int n = readMatrix("adj_matrix_bfs.txt", matrix);
    if (n <= 0) return 1;

    Graph g;
    g.n = n;
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            g.adj[i][j] = matrix[i][j];

    int src = 0;

    int dist[MAX_V], parent[MAX_V], order[MAX_V], order_len;

    printf("=== BFS из вершины %d ===\n\n", src);
    bfs(&g, src, dist, parent, order, &order_len);

    printf("Порядок обхода: ");
    for (int i = 0; i < order_len; i++) {
        if (i) printf(" -> ");
        printf("%d", order[i]);
    }
    printf("\n\n");

    printf("Расстояния и кратчайшие пути:\n");
    printf("Вершина\tРасстояние\tПуть\n");
    for (int i = 0; i < n; i++) {
        if (dist[i] == -1) {
            printf("%d\t\tНедостижима\n", i);
        } else {
            printf("%d\t\t%d\t\t", i, dist[i]);
            printPath(parent, i);
            printf("\n");
        }
    }

    // ---------- +4 балла: компоненты связности ----------
    printf("\n=== Компоненты связности ===\n");
    int comp = connectedComponents(&g);
    printf("Всего компонент: %d\n", comp);

    return 0;
}