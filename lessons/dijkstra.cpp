//@ name Dijkstra
//@ family graphs
//@ about The shortest way from one place to every other. Always settle the nearest place that is left, then see if it offers its neighbours a shorter way.
//@ labels Gate 2, ASAB, C2 Cafe, C1 Cafe, SEECS, Gate 1
//@ used Maps and navigation, sending internet traffic
//@ view graph g n at 10,45 34,14 36,76 62,16 64,74 90,45
#include <iostream>
using namespace std;

const int N = 6;
const int FAR = 999;
int n = 6;
int g[N][N] = {
    {0, 7, 3, 0, 0, 0},
    {7, 0, 1, 2, 6, 0},
    {3, 1, 0, 0, 8, 0},
    {0, 2, 0, 0, 4, 5},
    {0, 6, 8, 4, 0, 2},
    {0, 0, 0, 5, 2, 0}};
bool done[N];
int dist[N];
int parent[N];

int nearest() {
    int best = -1;
    for (int v = 0; v < n; v++) {
        if (!done[v] && (best == -1 || dist[v] < dist[best])) {
            best = v;
        }
    }
    return best;
}

//@ quiet Every place starts far away, except the start, which is 0.
void prepare(int start) {
    for (int v = 0; v < n; v++) {
        dist[v] = FAR;
        done[v] = false;
        parent[v] = -1;
    }
    dist[start] = 0;
}

//@ op Find the quickest ways | start=0 | O(V²) | Settle, then relax every neighbour
void dijkstra(int start) {
    prepare(start);
    for (int round = 0; round < n; round++) {
        int u = nearest();
        done[u] = true;
        for (int v = 0; v < n; v++) {
            if (g[u][v] != 0 && dist[u] + g[u][v] < dist[v]) {
                dist[v] = dist[u] + g[u][v];
                parent[v] = u;
            }
        }
    }
}

int main() {
    dijkstra(0);
    for (int v = 0; v < n; v++) cout << dist[v] << " ";
    return 0;
}
