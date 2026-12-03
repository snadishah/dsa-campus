//@ name Segment tree
//@ family trees
//@ about Every node keeps the sum of a stretch of the array. Any range can be built from a few of those stretches, and changing one value only changes the path above it.
//@ used Sales totals between two dates, live statistics
//@ view heap tree 15
#include <iostream>
using namespace std;

const int N = 8;
int a[N] = {5, 3, 8, 6, 2, 7, 4, 1};
int tree[15];

void build(int node, int left, int right) {
    if (left == right) {
        tree[node] = a[left];
        return;
    }
    int mid = (left + right) / 2;
    build(2 * node + 1, left, mid);
    build(2 * node + 2, mid + 1, right);
    tree[node] = tree[2 * node + 1] + tree[2 * node + 2];
}

int sum(int node, int left, int right, int from, int to) {
    if (to < left || right < from) {
        return 0;
    }
    if (from <= left && right <= to) {
        return tree[node];
    }
    int mid = (left + right) / 2;
    int x = sum(2 * node + 1, left, mid, from, to);
    int y = sum(2 * node + 2, mid + 1, right, from, to);
    return x + y;
}

//@ op Sum of a range | from=2 to=6 | O(log n) | Use whole stretches where possible
int rangeSum(int from, int to) {
    return sum(0, 0, N - 1, from, to);
}

//@ op Change a value | index=3 value=10 | O(log n) | Fix the leaf, then every parent above it
void change(int index, int value) {
    a[index] = value;
    int node = index + N - 1;
    tree[node] = value;
    while (node > 0) {
        node = (node - 1) / 2;
        tree[node] = tree[2 * node + 1] + tree[2 * node + 2];
    }
}

//@ op Build the tree | | O(n) | Children first, then add them up
void buildAll() {
    build(0, 0, N - 1);
}

//@ setup
void setup() {
    buildAll();
}

int main() {
    setup();
    cout << rangeSum(2, 6) << " ";
    change(3, 10);
    cout << rangeSum(2, 6) << " " << rangeSum(0, 7);
    return 0;
}
