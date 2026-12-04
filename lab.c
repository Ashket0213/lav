
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define N 10
#define PARTICLES 10
#define ITERATIONS 50

// Structure to store link information
struct Edge {
    int exists;
    float cost, delay;
};

// Structure to store particle information
struct Particle {
    int path[N], len;
    int pBest[N], pLen;
    float fitness, pBestFitness;
};

// Network adjacency matrix
struct Edge graph[N][N];

// Check whether an edge exists in a path
int hasEdge(int path[], int len, int u, int v) {
    int i;

    for (i = 0; i < len - 1; i++) {
        if (path[i] == u && path[i + 1] == v)
            return 1;
    }

    return 0;
}

// Generate a valid path using DFS
int dfs(int u, int dest, int visited[],
        int path[], int *len,
        int pBest[], int pLen,
        int gBest[], int gLen) {

    int i, j, count = 0;
    int neighbours[N];
    float score[N], temp;

    if (u == dest)
        return 1;

    visited[u] = 1;

    // Find connected and unvisited routers
    for (i = 0; i < N; i++) {
        if (graph[u][i].exists && !visited[i]) {

            neighbours[count] = i;
            score[count] = (float)rand() / RAND_MAX;

            // Prefer links from personal best
            if (hasEdge(pBest, pLen, u, i))
                score[count] += 1.5;

            // Prefer links from global best
            if (hasEdge(gBest, gLen, u, i))
                score[count] += 2.0;

            count++;
        }
    }

    // Sort neighbours according to preference
    for (i = 0; i < count; i++) {
        for (j = i + 1; j < count; j++) {

            if (score[i] < score[j]) {

                temp = score[i];
                score[i] = score[j];
                score[j] = temp;

                int t = neighbours[i];
                neighbours[i] = neighbours[j];
                neighbours[j] = t;
            }
        }
    }

    // Explore possible paths
    for (i = 0; i < count; i++) {

        int v = neighbours[i];

        path[*len] = v;
        (*len)++;

        if (dfs(v, dest, visited, path, len,
                pBest, pLen, gBest, gLen))
            return 1;

        (*len)--;
    }

    visited[u] = 0;
    return 0;
}

// Generate a candidate routing path
int generatePath(int src, int dest, int path[],
                 int *len, int pBest[], int pLen,
                 int gBest[], int gLen) {

    int visited[N] = {0};

    *len = 1;
    path[0] = src;

    return dfs(src, dest, visited, path, len,
               pBest, pLen, gBest, gLen);
}

// Calculate path fitness
float calculateFitness(int path[], int len) {

    int i;
    float cost = 0, delay = 0;

    for (i = 0; i < len - 1; i++) {

        int u = path[i];
        int v = path[i + 1];

        cost += graph[u][v].cost;
        delay += graph[u][v].delay;
    }

    // Fitness = Cost + 0.5 * Delay
    return cost + 0.5 * delay;
}

// Display path
void displayPath(int path[], int len) {

    int i;

    for (i = 0; i < len; i++) {
        printf("%d", path[i]);

        if (i != len - 1)
            printf(" -> ");
    }

    printf("\n");
}

// Main function
int main() {

    int i, j, m, src, dest;

    int gBest[N], gLen = 0;
    float gBestFitness = 999999;

    struct Particle p[PARTICLES];

    srand((unsigned int)time(NULL));

    // Input source and destination
    printf("Enter source and destination routers: ");
    scanf("%d %d", &src, &dest);

    if (src < 0 || src >= N || dest < 0 || dest >= N ||
        src == dest) {
        printf("Invalid source or destination!\n");
        return 0;
    }

    // Input number of links
    printf("Enter number of links: ");
    scanf("%d", &m);

    if (m < 0 || m > N * (N - 1) / 2) {
        printf("Invalid number of links!\n");
        return 0;
    }

    printf("Enter router1 router2 cost delay:\n");

    // Read network links
    for (i = 0; i < m; i++) {

        int u, v;
        float cost, delay;

        scanf("%d %d %f %f", &u, &v, &cost, &delay);

        if (u < 0 || u >= N || v < 0 || v >= N ||
            u == v || cost < 0 || delay < 0 ||
            graph[u][v].exists) {

            printf("Invalid link input!\n");
            return 0;
        }

        // Undirected network
        graph[u][v].exists = 1;
        graph[v][u].exists = 1;

        graph[u][v].cost = graph[v][u].cost = cost;
        graph[u][v].delay = graph[v][u].delay = delay;
    }

    // Initialize particles
    for (i = 0; i < PARTICLES; i++) {

        if (!generatePath(src, dest, p[i].path,
                          &p[i].len, NULL, 0, NULL, 0)) {

            printf("No valid path exists between routers!\n");
            return 0;
        }

        p[i].fitness =
            calculateFitness(p[i].path, p[i].len);

        // Initialize personal best
        p[i].pLen = p[i].len;
        p[i].pBestFitness = p[i].fitness;

        for (j = 0; j < p[i].len; j++)
            p[i].pBest[j] = p[i].path[j];

        // Initialize global best
        if (p[i].fitness < gBestFitness) {

            gBestFitness = p[i].fitness;
            gLen = p[i].len;

            for (j = 0; j < gLen; j++)
                gBest[j] = p[i].path[j];
        }
    }

    // PSO optimization
    for (int iter = 0; iter < ITERATIONS; iter++) {

        for (i = 0; i < PARTICLES; i++) {

            int newPath[N], newLen;

            // Generate new path using pBest and gBest
            if (generatePath(src, dest, newPath, &newLen,
                             p[i].pBest, p[i].pLen,
                             gBest, gLen)) {

                float newFitness =
                    calculateFitness(newPath, newLen);

                // Update personal best
                if (newFitness < p[i].pBestFitness) {

                    p[i].pBestFitness = newFitness;
                    p[i].pLen = newLen;

                    for (j = 0; j < newLen; j++)
                        p[i].pBest[j] = newPath[j];
                }

                // Update global best
                if (newFitness < gBestFitness) {

                    gBestFitness = newFitness;
                    gLen = newLen;

                    for (j = 0; j < newLen; j++)
                        gBest[j] = newPath[j];
                }
            }
        }
    }

    // Display final result
    printf("\n========== OPTIMIZED ROUTING RESULT ==========\n");

    printf("Source Router: %d\n", src);
    printf("Destination Router: %d\n", dest);

    printf("Best Routing Path: ");
    displayPath(gBest, gLen);

    printf("Minimum Fitness: %.2f\n", gBestFitness);

    printf("==============================================\n");

    return 0;
}





Enter source and destination routers: 0 9
Enter number of links: 10
Enter router1 router2 cost delay:
0 1 4 5
0 2 2 3
1 3 3 4
2 3 2 2
2 4 5 3
3 5 3 2
4 5 2 4
5 6 3 2
6 9 2 3
5 9 8 6
