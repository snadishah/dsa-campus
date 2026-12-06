//@ name More graph algorithms
//@ family graphs
//@ about Three questions about a whole graph. Which places are joined? Is there a way round in a circle? Can every place get one of two colours, so that each road joins two different colours?
//@ labels Gate 1, SEECS, NBS, C1 Cafe, Hostel A, Hostel B, Gym, Library
//@ used Finding islands in a network, spotting dependencies that wait for each other, splitting people into two teams
//@ view graph g n at 14,22 40,10 40,52 14,62 66,18 88,26 78,64 56,86
#include <iostream>
using namespace std;

const int N = 8;
int n = 8;
int g[N][N] = {
    {0, 1, 0, 1, 0, 0, 0, 0},
    {1, 0, 1, 0, 0, 0, 0, 0},
    {0, 1, 0, 1, 0, 0, 0, 0},
    {1, 0, 1, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 1, 1, 0},
    {0, 0, 0, 0, 1, 0, 1, 0},
    {0, 0, 0, 0, 1, 1, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0}};
bool visited[N];
int parent[N];
int group[N];
int side[N];

//@ quiet Forget everything from the last run.
void clear() {
    for (int i = 0; i < N; i++) {
        visited[i] = false;
        parent[i] = -1;
        group[i] = -1;
        side[i] = -1;
    }
}

void visit(int v, int number) {
    visited[v] = true;
    group[v] = number;
    for (int u = 0; u < n; u++) {
        if (g[v][u] == 1 && !visited[u]) {
            visit(u, number);
        }
    }
}

//@ op Connected parts | | O(V²) | Start a walk at every place that has no group yet
int components() {
    clear();
    int count = 0;
    for (int v = 0; v < n; v++) {
        if (!visited[v]) {
            visit(v, count);
            count++;
        }
    }
    cout << count << " separate parts" << endl;
    return count;
}

bool cycleFrom(int v) {
    visited[v] = true;
    for (int u = 0; u < n; u++) {
        if (g[v][u] != 1) {
            continue;
        }
        if (!visited[u]) {
            parent[u] = v;
            if (cycleFrom(u)) {
                return true;
            }
        } else if (u != parent[v]) {
            return true;
        }
    }
    return false;
}

//@ op Find a cycle | | O(V²) | A road to a place already visited, which is not the road we came by
bool hasCycle() {
    clear();
    for (int v = 0; v < n; v++) {
        if (!visited[v] && cycleFrom(v)) {
            cout << "Yes, there is a cycle" << endl;
            return true;
        }
    }
    cout << "No cycle" << endl;
    return false;
}

//@ op Two colours | start=0 | O(V²) | Breadth first: every neighbour gets the other colour
bool twoColours(int start) {
    clear();
    if (start < 0 || start >= n) {
        cout << "Choose a place from 0 to " << n - 1 << endl;
        return false;
    }
    int queue[N];
    int head = 0;
    int tail = 0;
    side[start] = 0;
    visited[start] = true;
    queue[tail] = start;
    tail++;
    while (head < tail) {
        int v = queue[head];
        head++;
        for (int u = 0; u < n; u++) {
            if (g[v][u] != 1) {
                continue;
            }
            if (side[u] == -1) {
                side[u] = 1 - side[v];
                visited[u] = true;
                queue[tail] = u;
                tail++;
            } else if (side[u] == side[v]) {
                cout << "No: " << v << " and " << u << " would get the same colour" << endl;
                return false;
            }
        }
    }
    cout << "Yes, this part can have two colours" << endl;
    return true;
}

//@ op Add a road | a=1 b=4 | O(1) | Join two places
void addRoad(int a, int b) {
    if (a < 0 || a >= n || b < 0 || b >= n || a == b) {
        cout << "Choose two different places from 0 to " << n - 1 << endl;
        return;
    }
    g[a][b] = 1;
    g[b][a] = 1;
}

//@ op Remove a road | a=0 b=3 | O(1) | Take a road away
void removeRoad(int a, int b) {
    if (a < 0 || a >= n || b < 0 || b >= n) {
        cout << "Choose places from 0 to " << n - 1 << endl;
        return;
    }
    g[a][b] = 0;
    g[b][a] = 0;
}

int main() {
    components();
    hasCycle();
    twoColours(0);
    twoColours(4);
    removeRoad(0, 3);
    hasCycle();
    addRoad(1, 7);
    components();
    return 0;
}
