//@ name Topological sort
//@ family graphs
//@ about Put tasks in an order where nothing comes before something it needs. Keep taking tasks that are waiting for nobody.
//@ labels Programming, Discrete Maths, Data Structures, Algorithms, AI, Final Project
//@ used Course prerequisites, building software, the level map of the game in this app
//@ view digraph g n at 10,22 10,74 36,48 60,18 62,78 88,48
#include <iostream>
using namespace std;

const int N = 6;
int n = 6;
int g[N][N] = {
    {0, 0, 1, 1, 0, 0},
    {0, 0, 1, 0, 1, 0},
    {0, 0, 0, 1, 1, 0},
    {0, 0, 0, 0, 0, 1},
    {0, 0, 0, 0, 0, 1},
    {0, 0, 0, 0, 0, 0}};
int waiting[N];
bool done[N];
int order[N];

//@ op Put the courses in order | | O(V + E) | waiting[v] counts what v still needs
void topologicalSort() {
    for (int v = 0; v < n; v++) {
        waiting[v] = 0;
        done[v] = false;
        for (int u = 0; u < n; u++) {
            waiting[v] += g[u][v];
        }
    }
    int count = 0;
    while (count < n) {
        int u = 0;
        while (u < n && (done[u] || waiting[u] != 0)) {
            u++;
        }
        if (u == n) {
            cout << "There is a cycle" << endl;
            return;
        }
        done[u] = true;
        order[count] = u;
        count++;
        for (int v = 0; v < n; v++) {
            if (g[u][v] != 0) {
                waiting[v]--;
            }
        }
    }
}

int main() {
    topologicalSort();
    for (int i = 0; i < n; i++) cout << order[i] << " ";
    return 0;
}
