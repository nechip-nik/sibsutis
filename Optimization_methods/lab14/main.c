#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <time.h>

#define MAX_V 100
#define INF 1000000000

// ---------- Структура графа ----------
typedef struct {
    int graph[MAX_V][MAX_V];
    int vertex_count;
    int start;
    int end;
    int paths[1000][MAX_V];
    int path_len[1000];
    int path_count;
} Graph;

// ---------- Инициализация ----------
void initGraph(Graph *g, int matrix[MAX_V][MAX_V], int n, int source, int sink) {
    g->vertex_count = n;
    g->start = source;
    g->end = sink;
    g->path_count = 0;
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            g->graph[i][j] = matrix[i][j];
}

// ---------- Поиск пути в ширину (Edmonds-Karp) ----------
bool find_path_BFS(Graph *g, int parent[]) {
    bool visited[MAX_V] = {false};
    int queue[MAX_V], head = 0, tail = 0;

    for (int i = 0; i < g->vertex_count; i++) parent[i] = -1;

    queue[tail++] = g->start;
    visited[g->start] = true;

    while (head < tail) {
        int u = queue[head++];
        for (int v = 0; v < g->vertex_count; v++) {
            if (!visited[v] && g->graph[u][v] > 0) {
                queue[tail++] = v;
                visited[v] = true;
                parent[v] = u;
            }
        }
    }
    return visited[g->end];
}

// ---------- Поиск пути в глубину (Ford-Fulkerson) ----------
static bool dfs_first_path(Graph *g, int u, bool visited[], int parent[]) {
    if (u == g->end) return true;
    visited[u] = true;
    for (int v = 0; v < g->vertex_count; v++) {
        if (!visited[v] && g->graph[u][v] > 0) {
            parent[v] = u;
            if (dfs_first_path(g, v, visited, parent)) return true;
        }
    }
    return false;
}

bool find_path_DFS(Graph *g, int parent[]) {
    bool visited[MAX_V] = {false};
    for (int i = 0; i < g->vertex_count; i++) parent[i] = -1;
    return dfs_first_path(g, g->start, visited, parent);
}

// ---------- Сохранение пути и обновление остаточной сети ----------
void save_path(Graph *g, int parent[], int path_flow) {
    int path[MAX_V], len = 0;
    int s = g->end;
    while (s != -1) {
        path[len++] = s;
        if (s == g->start) break;
        s = parent[s];
    }
    // разворачиваем путь (от истока к стоку)
    for (int i = 0; i < len / 2; i++) {
        int t = path[i]; path[i] = path[len - 1 - i]; path[len - 1 - i] = t;
    }
    for (int i = 0; i < len; i++) g->paths[g->path_count][i] = path[i];
    g->path_len[g->path_count] = len;
    g->path_count++;

    // обновление остаточной сети
    int v = g->end;
    while (v != g->start) {
        int u = parent[v];
        g->graph[u][v] -= path_flow;
        g->graph[v][u] += path_flow;
        v = u;
    }
}

// ---------- Основной алгоритм ----------
int transport(Graph *g, bool use_bfs) {
    int parent[MAX_V];
    int max_flow = 0;
    int iters = 0;

    while (use_bfs ? find_path_BFS(g, parent) : find_path_DFS(g, parent)) {
        iters++;
        int path_flow = INF;
        for (int v = g->end; v != g->start; v = parent[v])
            if (g->graph[parent[v]][v] < path_flow)
                path_flow = g->graph[parent[v]][v];

        save_path(g, parent, path_flow);
        max_flow += path_flow;
    }
    printf("Итераций поиска - %d\n", iters);
    return max_flow;
}

// ---------- Чтение матрицы из файла ----------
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

// ---------- Печать найденных путей ----------
void print_paths(Graph *g) {
    for (int i = 0; i < g->path_count; i++) {
        for (int j = 0; j < g->path_len[i]; j++) {
            if (j) printf(" -> ");
            printf("%d", g->paths[i][j]);
        }
        printf("\n");
    }
}

// ---------- main ----------
int main(void) {
    int matrix[MAX_V][MAX_V];
    int n = readMatrix("adj_matrix3.txt", matrix);
    if (n <= 0) return 1;

    int source = 0;
    int sink = 3;

    // --- Прогон 1: Форд–Фалкерсон (DFS) ---
    Graph g1;
    initGraph(&g1, matrix, n, source, sink);
    clock_t start1 = clock();
    int flow1 = transport(&g1, false);
    clock_t end1 = clock();
    printf("\n=== Форд–Фалкерсон (DFS) ===\n");
    printf("Максимальный поток: %d\n", flow1);
    printf("Найденные пути:\n");
    print_paths(&g1);
    printf("Время: %.6f с\n", (double)(end1 - start1) / CLOCKS_PER_SEC);

    // --- Прогон 2: Эдмондс–Карп (BFS) ---
    Graph g2;
    initGraph(&g2, matrix, n, source, sink);
    clock_t start2 = clock();
    int flow2 = transport(&g2, true);
    clock_t end2 = clock();
    printf("\n=== Эдмондс–Карп (BFS) ===\n");
    printf("Максимальный поток: %d\n", flow2);
    printf("Найденные пути:\n");
    print_paths(&g2);
    printf("Время: %.6f с\n", (double)(end2 - start2) / CLOCKS_PER_SEC);

    // --- Проверка совпадения ---
    printf("\nПотоки совпадают: %s\n", (flow1 == flow2) ? "да" : "НЕТ!");

    return 0;
}