#include <stdio.h>
#include <stdbool.h>
#include <limits.h>
#include <stdlib.h>

#define V 5
#define INF 99999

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
    MinHeap *h = (MinHeap*)malloc(sizeof(MinHeap));
    h->data = (HeapNode*)malloc(sizeof(HeapNode) * capacity);
    h->size = 0;
    h->capacity = capacity;
    return h;
}

void swap(HeapNode *a, HeapNode *b) {
    HeapNode t = *a; *a = *b; *b = t;
}

void heapifyUp(MinHeap *h, int i) {
    while (i > 0 && h->data[(i - 1) / 2].dist > h->data[i].dist) {
        swap(&h->data[i], &h->data[(i - 1) / 2]);
        i = (i - 1) / 2;
    }
}

void heapifyDown(MinHeap *h, int i) {
    int smallest = i;
    int l = 2 * i + 1, r = 2 * i + 2;
    if (l < h->size && h->data[l].dist < h->data[smallest].dist) smallest = l;
    if (r < h->size && h->data[r].dist < h->data[smallest].dist) smallest = r;
    if (smallest != i) {
        swap(&h->data[i], &h->data[smallest]);
        heapifyDown(h, smallest);
    }
}

void push(MinHeap *h, int vertex, int dist) {
    if (h->size == h->capacity) return; // упрощение: в Дейкстре вершин не больше V
    h->data[h->size].vertex = vertex;
    h->data[h->size].dist = dist;
    heapifyUp(h, h->size);
    h->size++;
}

HeapNode pop(MinHeap *h) {
    HeapNode top = h->data[0];
    h->data[0] = h->data[h->size - 1];
    h->size--;
    heapifyDown(h, 0);
    return top;
}

bool isEmpty(MinHeap *h) { return h->size == 0; }
void freeHeap(MinHeap *h) { free(h->data); free(h); }

// ---------- Восстановление пути ----------
void printPath(int parent[], int j) {
    if (parent[j] == -1) { printf("%d", j); return; }
    printPath(parent, parent[j]);
    printf(" -> %d", j);
}

void printSolution(int dist[], int parent[], int src) {
    printf("\nИтоговые результаты от вершины %d:\n", src);
    printf("Вершина \t Расстояние \t Путь\n");
    for (int i = 0; i < V; i++) {
        if (dist[i] == INF) printf("%d \t\t %s\n", i, "Недостижима");
        else {
            printf("%d \t\t %d \t\t ", i, dist[i]);
            printPath(parent, i);
            printf("\n");
        }
    }
}

// ---------- Быстрый Дейкстра (куча) ----------
void dijkstraFast(int graph[V][V], int src) {
    int dist[V];
    bool visited[V];
    int parent[V];
    MinHeap *heap = createHeap(V * V);

    for (int i = 0; i < V; i++) {
        dist[i] = INF;
        visited[i] = false;
        parent[i] = -1;
    }
    dist[src] = 0;
    push(heap, src, 0);

    printf("Инициализация (шаг 0): ");
    for (int i = 0; i < V; i++) {
        if (dist[i] == INF) printf("inf ");
        else printf("%d ", dist[i]);
    }
    printf("\n");

    int step = 0;
    while (!isEmpty(heap)) {
        HeapNode node = pop(heap);
        int u = node.vertex;

        // Устаревшая запись в куче — пропускаем
        if (node.dist > dist[u]) continue;
        if (visited[u]) continue;
        visited[u] = true;
        step++;

        printf("Шаг %d: выбрана вершина %d (D = %d)\n", step, u, dist[u]);

        for (int v = 0; v < V; v++) {
            if (!visited[v] && graph[u][v] != INF && dist[u] != INF &&
                dist[u] + graph[u][v] < dist[v]) {
                int old = dist[v];
                dist[v] = dist[u] + graph[u][v];
                parent[v] = u;
                push(heap, v, dist[v]);
                printf("   обновлена вершина %d: ", v);
                if (old == INF) printf("inf"); else printf("%d", old);
                printf(" -> %d\n", dist[v]);
            }
        }

        printf("   Текущие расстояния: ");
        for (int i = 0; i < V; i++) {
            if (dist[i] == INF) printf("inf ");
            else printf("%d ", dist[i]);
        }
        printf("\n\n");
    }

    printSolution(dist, parent, src);
    freeHeap(heap);
}

int main() {
    int graph[V][V] = {
        { 0,   25,  15,   7,   2 },
        { 25,   0,   6, INF, INF },
        { 15,   6,   0,   4, INF },
        {  7, INF,   4,   0,   3 },
        {  2, INF, INF,   3,   0 }
    };

    printf("Алгоритм Дейкстры (быстрый, с бинарной кучей).\n\n");
    dijkstraFast(graph, 0);

    return 0;
}