#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#define SIZE 1000
#define VERTICES (SIZE * SIZE)
#define START 0
#define TARGET (VERTICES - 1)
#define GRID_COST 1
#define INF INT_MAX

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

// ---------- Бинарная min-куча ----------
typedef struct {
    int vertex;
    int dist;
} HeapNode;

typedef struct {
    HeapNode *data;
    int size;
    int capacity;
} MinHeap;

MinHeap* createHeap(int capacity) {
    MinHeap *h = malloc(sizeof(MinHeap));
    h->data = malloc(capacity * sizeof(HeapNode));
    h->size = 0;
    h->capacity = capacity;
    return h;
}

void swapNodes(HeapNode *a, HeapNode *b) {
    HeapNode t = *a; *a = *b; *b = t;
}

void heapifyUp(MinHeap *h, int i) {
    while (i > 0 && h->data[(i - 1) / 2].dist > h->data[i].dist) {
        swapNodes(&h->data[i], &h->data[(i - 1) / 2]);
        i = (i - 1) / 2;
    }
}

void heapifyDown(MinHeap *h, int i) {
    int smallest = i;
    int l = 2 * i + 1, r = 2 * i + 2;
    if (l < h->size && h->data[l].dist < h->data[smallest].dist) smallest = l;
    if (r < h->size && h->data[r].dist < h->data[smallest].dist) smallest = r;
    if (smallest != i) {
        swapNodes(&h->data[i], &h->data[smallest]);
        heapifyDown(h, smallest);
    }
}

void pushHeap(MinHeap *h, int vertex, int dist) {
    if (h->size == h->capacity) {
        h->capacity *= 2;
        h->data = realloc(h->data, h->capacity * sizeof(HeapNode));
    }
    h->data[h->size].vertex = vertex;
    h->data[h->size].dist = dist;
    heapifyUp(h, h->size);
    h->size++;
}

HeapNode popHeap(MinHeap *h) {
    HeapNode top = h->data[0];
    h->data[0] = h->data[h->size - 1];
    h->size--;
    heapifyDown(h, 0);
    return top;
}

int isEmptyHeap(MinHeap *h) { return h->size == 0; }

void freeHeap(MinHeap *h) {
    free(h->data);
    free(h);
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
        // пропускаем пробелы и '('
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
// Каждая вершина имеет до 4 соседей по сетке + дополнительные рёбра.
// Для экономии памяти используем массив EdgeList.
void buildGraph(EdgeList **graph, EdgeList *extraEdges) {
    for (int vertex = 0; vertex < VERTICES; vertex++) {
        initEdgeList(&(*graph)[vertex]);
        int row = vertex / SIZE;
        int col = vertex % SIZE;

        if (row > 0)        addEdge(&(*graph)[vertex], vertex - SIZE, GRID_COST);
        if (row < SIZE - 1) addEdge(&(*graph)[vertex], vertex + SIZE, GRID_COST);
        if (col > 0)        addEdge(&(*graph)[vertex], vertex - 1, GRID_COST);
        if (col < SIZE - 1) addEdge(&(*graph)[vertex], vertex + 1, GRID_COST);

        // дополнительные рёбра
        for (int i = 0; i < extraEdges[vertex].size; i++) {
            addEdge(&(*graph)[vertex],
                    extraEdges[vertex].data[i].to,
                    extraEdges[vertex].data[i].cost);
        }
    }
}

// ---------- Быстрый Дейкстра ----------
// Возвращает стоимость пути или -1, если пути нет.
// Путь сохраняется в path[] (в обратном порядке от TARGET к START), pathLen — длина.
int dijkstraFast(EdgeList *graph, int **pathOut, int *pathLenOut) {
    int *dist = malloc(VERTICES * sizeof(int));
    int *prev = malloc(VERTICES * sizeof(int));
    if (!dist || !prev) { perror("malloc"); exit(1); }

    for (int i = 0; i < VERTICES; i++) {
        dist[i] = INF;
        prev[i] = -1;
    }

    MinHeap *heap = createHeap(16);
    dist[START] = 0;
    pushHeap(heap, START, 0);

    while (!isEmptyHeap(heap)) {
        HeapNode node = popHeap(heap);
        int u = node.vertex;

        // устаревшая запись
        if (node.dist != dist[u]) continue;
        if (u == TARGET) break;

        for (int i = 0; i < graph[u].size; i++) {
            int v = graph[u].data[i].to;
            int cost = graph[u].data[i].cost;
            int newDist = dist[u] + cost;
            if (newDist < dist[v]) {
                dist[v] = newDist;
                prev[v] = u;
                pushHeap(heap, v, newDist);
            }
        }
    }

    freeHeap(heap);

    if (dist[TARGET] == INF) {
        free(dist); free(prev);
        *pathOut = NULL;
        *pathLenOut = 0;
        return -1;
    }

    // восстановление пути
    int *path = malloc(VERTICES * sizeof(int));
    int len = 0;
    int cur = TARGET;
    while (cur != -1) {
        path[len++] = cur;
        if (cur == START) break;
        cur = prev[cur];
    }
    // разворачиваем
    for (int i = 0; i < len / 2; i++) {
        int t = path[i]; path[i] = path[len - 1 - i]; path[len - 1 - i] = t;
    }

    int result = dist[TARGET];
    free(dist); free(prev);
    *pathOut = path;
    *pathLenOut = len;
    return result;
}

int main(void) {
    EdgeList *extraEdges;
    readEdges("edges.txt", &extraEdges);

    EdgeList *graph = calloc(VERTICES, sizeof(EdgeList));
    if (!graph) { perror("calloc"); return 1; }

    buildGraph(&graph, extraEdges);

    int *path = NULL;
    int pathLen = 0;
    int cost = dijkstraFast(graph, &path, &pathLen);

    if (cost < 0) {
        printf("Пути нет\n");
    } else {
        for (int i = 0; i < pathLen; i++) {
            if (i) printf(" -> ");
            printf("%d", path[i]);
        }
        printf("\nСтоимость: %d\n", cost);
    }

    // очистка
    for (int i = 0; i < VERTICES; i++) {
        freeEdgeList(&graph[i]);
        freeEdgeList(&extraEdges[i]);
    }
    free(graph);
    free(extraEdges);
    free(path);

    return 0;
}