//@ name Spanning trees
//@ family graphs
//@ about Join every place with the least cable. Prim grows one tree from a start. Kruskal takes the cheapest edges anywhere and skips the ones that would make a loop.
//@ labels Admin Block, C1 Cafe, SINES, C2 Cafe, SEECS, Gym
//@ used Electricity grids, water pipes, network cables
//@ view graph g n at 12,20 48,10 86,22 22,74 56,62 86,84
#include <iostream>
using namespace std;

const int N = 6;
const int FAR = 999;
int n = 6;
int g[N][N] = {
    {0, 4, 0, 6, 5, 0},
    {4, 0, 3, 0, 7, 0},
    {0, 3, 0, 0, 2, 8},
    {6, 0, 0, 0, 9, 0},
    {5, 7, 2, 9, 0, 1},
    {0, 0, 8, 0, 1, 0}};
bool done[N];
int dist[N];
int parent[N];

//@ quiet Nothing is joined yet. Only the start costs nothing to reach.
void prepare(int start) {
    for (int v = 0; v < n; v++) {
        dist[v] = FAR;
        done[v] = false;
        parent[v] = -1;
    }
    dist[start] = 0;
}

//@ op Prim | start=0 | O(V²) | Always add the node that is cheapest to reach
int prim(int start) {
    int total = 0;
    prepare(start);
    for (int round = 0; round < n; round++) {
        int u = -1;
        for (int v = 0; v < n; v++) {
            if (!done[v] && (u == -1 || dist[v] < dist[u])) {
                u = v;
            }
        }
        done[u] = true;
        total += dist[u];
        for (int v = 0; v < n; v++) {
            if (g[u][v] != 0 && !done[v] && g[u][v] < dist[v]) {
                dist[v] = g[u][v];
                parent[v] = u;
            }
        }
    }
    return total;
}

int leader[N];
bool used[N][N];

int find(int x) {
    while (leader[x] != x) {
        x = leader[x];
    }
    return x;
}

//@ quiet Every place is its own leader, and no edge has been used.
void separate() {
    for (int v = 0; v < n; v++) {
        leader[v] = v;
        parent[v] = -1;
        done[v] = false;
        for (int w = 0; w < n; w++) used[v][w] = false;
    }
}

//@ op Kruskal | | O(E²) here | Cheapest edge first, skip it if both ends are already joined
int kruskal() {
    int total = 0;
    separate();
    int joined = 0;
    int last = 0;
    while (joined < n - 1) {
        int a = -1;
        int b = -1;
        for (int u = 0; u < n; u++) {
            for (int v = u + 1; v < n; v++) {
                if (g[u][v] > 0 && !used[u][v] && (a == -1 || g[u][v] < g[a][b])) {
                    a = u;
                    b = v;
                }
            }
        }
        used[a][b] = true;
        if (find(a) != find(b)) {
            leader[find(b)] = find(a);
            done[a] = done[b] = true;
            total += g[a][b];
            joined++;
        }
    }
    return total;
}

int main() {
    cout << prim(0) << " " << kruskal();
    return 0;
}
