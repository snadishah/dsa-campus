//@ name BFS and DFS
//@ family graphs
//@ about Two ways to visit a whole graph. Breadth first uses a queue and spreads out like water. Depth first uses the call stack and follows one path to its end.
//@ labels Gate 2, IESE, C2 Cafe, C1 Cafe, SEECS, Gate 1, Library, Hostels
//@ used Fewest clicks between two people, solving mazes, finding connected parts
//@ view graph g n at 12,30 34,10 34,55 58,12 58,56 82,32 82,78 12,80
#include <iostream>
using namespace std;

const int N = 8;
int n = 8;
int g[N][N] = {
    {0, 1, 1, 0, 0, 0, 0, 1},
    {1, 0, 0, 1, 0, 0, 0, 0},
    {1, 0, 0, 1, 1, 0, 0, 0},
    {0, 1, 1, 0, 0, 1, 0, 0},
    {0, 0, 1, 0, 0, 1, 1, 0},
    {0, 0, 0, 1, 1, 0, 0, 0},
    {0, 0, 0, 0, 1, 0, 0, 0},
    {1, 0, 0, 0, 0, 0, 0, 0}};
bool visited[N];
int dist[N];

//@ quiet Nobody has been visited yet.
void clear() {
    for (int i = 0; i < N; i++) {
        visited[i] = false;
        dist[i] = -1;
    }
}

//@ op Breadth first (BFS) | start=0 | O(V + E) | Nearest nodes first, using a queue
void bfs(int start) {
    clear();
    int queue[N];
    int front = 0;
    int rear = 0;
    queue[rear++] = start;
    visited[start] = true;
    dist[start] = 0;
    while (front < rear) {
        int u = queue[front++];
        cout << u << " ";
        for (int v = 0; v < n; v++) {
            if (g[u][v] != 0 && !visited[v]) {
                visited[v] = true;
                dist[v] = dist[u] + 1;
                queue[rear++] = v;
            }
        }
    }
}

void visit(int u, int depth) {
    visited[u] = true;
    dist[u] = depth;
    cout << u << " ";
    for (int v = 0; v < n; v++) {
        if (g[u][v] != 0 && !visited[v]) {
            visit(v, depth + 1);
        }
    }
}

//@ op Depth first (DFS) | start=0 | O(V + E) | Go as far as you can, then step back
void dfs(int start) {
    clear();
    visit(start, 0);
}

int main() {
    bfs(0);
    cout << "| ";
    dfs(0);
    return 0;
}
