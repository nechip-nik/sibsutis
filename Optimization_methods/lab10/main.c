#include <stdio.h>
#include <limits.h>

#define V 7
#define INF 99999

void printDistances(int dist[], int step) {
    printf("Шаг %d: ", step);
    for (int i = 0; i < V; i++) {
        if (dist[i] == INF) printf("inf ");
        else printf("%d ", dist[i]);
    }
    printf("\n");
}

void printPath(int parent[], int j) {
    if (parent[j] == -1) {
        printf("%d", j);
        return;
    }
    printPath(parent, parent[j]);
    printf(" -> %d", j);
}

void fordBellman(int graph[V][V], int src) {
    int dist[V];
    int parent[V];

    for (int i = 0; i < V; i++) {
        dist[i] = INF;
        parent[i] = -1;
    }
    dist[src] = 0;

    printf("Инициализация (шаг 0): ");
    printDistances(dist, 0);

    for (int k = 1; k < V; k++) {
        int updated = 0;

        int temp[V];
        int tempParent[V];
        for (int i = 0; i < V; i++) {
            temp[i] = dist[i];
            tempParent[i] = parent[i];
        }

        for (int j = 0; j < V; j++) {
            for (int i = 0; i < V; i++) {
                if (graph[j][i] != INF && dist[j] != INF) {
                    if (dist[j] + graph[j][i] < temp[i]) {
                        temp[i] = dist[j] + graph[j][i];
                        tempParent[i] = j;
                        updated = 1;
                    }
                }
            }
        }

        for (int i = 0; i < V; i++) {
            dist[i] = temp[i];
            parent[i] = tempParent[i];
        }

        printDistances(dist, k);

        if (!updated) {
            printf("-> Алгоритм стабилизировался на шаге %d.\n", k);
            break;
        }
    }

    printf("\nИтоговые результаты от вершины %d:\n", src);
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

int main() {
    int graph[V][V] = {
        {  0,   25,   15,    7,    2 },
        { 25,    0,    6,  INF,  INF },
        { 15,    6,    0,    4,  INF },
        {  7,  INF,    4,    0,    3 },
        {  2,  INF,  INF,    3,    0 }
    };

    printf("Алгоритм Форда-Беллмана.\n\n");
    fordBellman(graph, 0);

    return 0;
}