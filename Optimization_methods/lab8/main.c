#include <stdio.h>
#include <stdbool.h>
#include <limits.h>

#define V 5
#define INF 99999

int minDistance(int dist[], bool sptSet[]) {
    int min = INF, min_index = -1;

    for (int v = 0; v < V; v++) {
        if (sptSet[v] == false && dist[v] <= min) {
            min = dist[v];
            min_index = v;
        }
    }
    return min_index;
}

void printPath(int parent[], int j) {
    if (parent[j] == -1) {
        printf("%d ", j);
        return;
    }
    printPath(parent, parent[j]);
    printf("-> %d ", j);
}

void printSolution(int dist[], int parent[], int src) {
    printf("Вершина \t Расстояние \t Путь\n");
    for (int i = 0; i < V; i++) {
        if (dist[i] == INF) {
            printf("%d \t\t %s\n", i, "Недостижима");
        } else {
            printf("%d \t\t %d \t\t ", i, dist[i]);
            printPath(parent, i);
            printf("\n");
        }
    }
}

void dijkstra(int graph[V][V], int src) {
    int dist[V];
    bool sptSet[V];
    int parent[V];

    for (int i = 0; i < V; i++) {
        dist[i] = INF;
        sptSet[i] = false;
        parent[i] = -1;
    }

    dist[src] = 0;

    for (int count = 0; count < V - 1; count++) {
        int u = minDistance(dist, sptSet);

        if (u == -1) break;

        sptSet[u] = true;

        for (int v = 0; v < V; v++) {
            if (!sptSet[v] && graph[u][v] != INF && dist[u] != INF && 
                dist[u] + graph[u][v] < dist[v]) {
                dist[v] = dist[u] + graph[u][v];
                parent[v] = u;
            }
        }
    }

    printSolution(dist, parent, src);
}

int main() {
    int graph[V][V] = {
        { 0,   25,  15,   7,   2 },
        { 25,   0,   6, INF, INF },
        { 15,   6,   0,   4, INF },
        {  7, INF,   4,   0,   3 },
        {  2, INF, INF,   3,   0 }
    };

    printf("Алгоритм Дейкстры.\n\n");
    dijkstra(graph, 0);

    return 0;
}