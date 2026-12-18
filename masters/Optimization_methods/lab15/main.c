#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SIZE 1000
#define VERTICES (SIZE * SIZE)
#define START 0
#define TARGET (VERTICES - 1)
#define GRID_COST 1
#define INF (-1)

// ---------- Динамический массив рёбер ----------
typedef struct {
    int to;
    int cost;
} Edge;

typedef struct {
    Edge *data;
    int size;
    int capacity;
} EdgeList;

void initEdgeList(EdgeList *list) {
    list->data = NULL;
    list->size = 0;
    list->capacity = 0;
}

void addEdge(EdgeList *list, int to, int cost) {
    if (list->size == list->capacity) {
        list->capacity = list->capacity ? list->capacity * 2 : 4;
        list->data = realloc(list->data, list->capacity * sizeof(Edge));
        if (!list->data) { perror("realloc"); exit(1); }
    }
    list->data[list->size].to = to;
    list->data[list->size].cost = cost;
    list->size++;
}

void freeEdgeList(EdgeList *list) {
    free(list->data);
}

// ---------- Очередь для BFS ----------
typedef struct {
    int *data;
    int head;
    int tail;
    int capacity;
} Queue;

Queue* createQueue(int capacity) {
    Queue *q = malloc(sizeof(Queue));
    q->data = malloc(capacity * sizeof(int));
    q->head = 0;
    q->tail = 0;
    q->capacity = capacity;
    return q;
}

void enqueue(Queue *q, int v) {
    if (q->tail == q->capacity) {
        q->capacity *= 2;
        q->data = realloc(q->data, q->capacity * sizeof(int));
    }
    q->data[q->tail++] = v;
}

int dequeue(Queue *q) {
    return q->data[q->head++];
}

int isEmptyQueue(Queue *q) {
    return q->head == q->tail;
}

void freeQueue(Queue *q) {
    free(q->data);
    free(q);
}

// ---------- Чтение дополнительных рёбер ----------
void readEdges(const char *filename, EdgeList **extraEdges) {
    *extraEdges = calloc(VERTICES, sizeof(EdgeList));
    if (!*extraEdges) { perror("calloc"); exit(1); }

    for (int i = 0; i < VERTICES; i++) initEdgeList(&(*extraEdges)[i]);

    FILE *f = fopen(filename, "r");
    if (!f) { perror("Не удалось открыть edges.txt"); return; }

    char line[256];
    while (fgets(line, sizeof(line), f)) {
        char *p = line;
        while (*p == ' ' || *p == '\t' || *p == '(') p++;
        if (*p == '\n' || *p == '\0') continue;
        int src, dst, cost;
        if (sscanf(p, "%d,%d,%d", &src, &dst, &cost) == 3) {
            if (src >= 0 && src < VERTICES) {
                addEdge(&(*extraEdges)[src], dst, cost);
            }
        }
    }
    fclose(f);
}

// ---------- Построение графа ----------
void buildGraph(EdgeList **graph, EdgeList *extraEdges) {
    for (int vertex = 0; vertex < VERTICES; vertex++) {
        initEdgeList(&(*graph)[vertex]);
        int row = vertex / SIZE;
        int col = vertex % SIZE;

        if (row > 0)        addEdge(&(*graph)[vertex], vertex - SIZE, GRID_COST);
        if (row < SIZE - 1) addEdge(&(*graph)[vertex], vertex + SIZE, GRID_COST);
        if (col > 0)        addEdge(&(*graph)[vertex], vertex - 1, GRID_COST);
        if (col < SIZE - 1) addEdge(&(*graph)[vertex], vertex + 1, GRID_COST);

        for (int i = 0; i < extraEdges[vertex].size; i++) {
            addEdge(&(*graph)[vertex],
                    extraEdges[vertex].data[i].to,
                    extraEdges[vertex].data[i].cost);
        }
    }
}

// ---------- BFS ----------
// Возвращает стоимость пути или -1, если пути нет.
// Путь сохраняется в pathOut (от START до TARGET), pathLenOut — длина.
int bfs(EdgeList *graph, int **pathOut, int *pathLenOut) {
    int *dist = malloc(VERTICES * sizeof(int));
    int *prev = malloc(VERTICES * sizeof(int));
    if (!dist || !prev) { perror("malloc"); exit(1); }

    for (int i = 0; i < VERTICES; i++) {
        dist[i] = INF;
        prev[i] = -1;
    }

    Queue *q = createQueue(16);
    dist[START] = 0;
    enqueue(q, START);

    while (!isEmptyQueue(q)) {
        int u = dequeue(q);
        if (u == TARGET) break;

        for (int i = 0; i < graph[u].size; i++) {
            int v = graph[u].data[i].to;
            int cost = graph[u].data[i].cost;
            if (dist[v] == INF) {
                dist[v] = dist[u] + cost;
                prev[v] = u;
                enqueue(q, v);
            }
        }
    }

    freeQueue(q);

    if (dist[TARGET] == INF) {
        free(dist); free(prev);
        *pathOut = NULL;
        *pathLenOut = 0;
        return -1;
    }

    int *path = malloc(VERTICES * sizeof(int));
    int len = 0;
    int cur = TARGET;
    while (cur != -1) {
        path[len++] = cur;
        if (cur == START) break;
        cur = prev[cur];
    }
    for (int i = 0; i < len / 2; i++) {
        int t = path[i]; path[i] = path[len - 1 - i]; path[len - 1 - i] = t;
    }

    int result = dist[TARGET];
    free(dist); free(prev);
    *pathOut = path;
    *pathLenOut = len;
    return result;
}

// ---------- main ----------
int main(void) {
    EdgeList *extraEdges;
    readEdges("edges.txt", &extraEdges);

    EdgeList *graph = calloc(VERTICES, sizeof(EdgeList));
    if (!graph) { perror("calloc"); return 1; }

    buildGraph(&graph, extraEdges);

    int *path = NULL;
    int pathLen = 0;
    int cost = bfs(graph, &path, &pathLen);

    if (cost < 0) {
        printf("Пути нет\n");
    } else {
        for (int i = 0; i < pathLen; i++) {
            if (i) printf(" -> ");
            printf("%d", path[i]);
        }
        printf("\nСтоимость пути: %d\n", cost);
    }

    for (int i = 0; i < VERTICES; i++) {
        freeEdgeList(&graph[i]);
        freeEdgeList(&extraEdges[i]);
    }
    free(graph);
    free(extraEdges);
    free(path);

    return 0;
}