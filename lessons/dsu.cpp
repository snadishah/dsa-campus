//@ name Disjoint sets
//@ family graphs
//@ about Who belongs together? Every group has a leader. To join two groups, one leader follows the other. Path compression keeps the trees flat.
//@ used Friend groups, finding loops, Kruskal's algorithm
//@ view forest parent n
#include <iostream>
using namespace std;

const int N = 10;
int n = 10;
int parent[N];
int members[N];

//@ op Find the leader | x=4 | O(1) almost | Climb to the top, then point straight at it
int find(int x) {
    if (parent[x] == x) {
        return x;
    }
    parent[x] = find(parent[x]);
    return parent[x];
}

//@ op Join two groups | a=2 b=7 | O(1) almost | The smaller group follows the bigger one
bool join(int a, int b) {
    a = find(a);
    b = find(b);
    if (a == b) {
        return false;
    }
    if (members[a] < members[b]) {
        swap(a, b);
    }
    parent[b] = a;
    members[a] += members[b];
    return true;
}

//@ op Same group? | a=1 b=6 | O(1) almost | Same leader means same group
bool same(int a, int b) {
    return find(a) == find(b);
}

//@ setup
void setup() {
    for (int i = 0; i < n; i++) {
        parent[i] = i;
        members[i] = 1;
    }
    join(0, 1);
    join(2, 3);
    join(0, 2);
    join(4, 5);
    join(0, 4);
    join(6, 7);
    join(8, 9);
}

int main() {
    setup();
    cout << find(5) << same(1, 6) << join(5, 9) << same(8, 3);
    return 0;
}
