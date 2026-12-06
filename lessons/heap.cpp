//@ name Heap
//@ family heaps
//@ about A tree packed into an array: the children of place i are at 2i+1 and 2i+2. Every parent is bigger than its children, so the largest value is always on top.
//@ used Hospital queues, task schedulers, Dijkstra's algorithm
//@ edit a n
//@ view heap a n
#include <iostream>
using namespace std;

const int MAX = 15;
int a[MAX] = {90, 70, 80, 30, 60, 50, 40, 20};
int n = 8;

void siftUp(int i) {
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (a[parent] >= a[i]) {
            break;
        }
        swap(a[parent], a[i]);
        i = parent;
    }
}

void siftDown(int i, int size) {
    while (2 * i + 1 < size) {
        int child = 2 * i + 1;
        if (child + 1 < size && a[child + 1] > a[child]) {
            child++;
        }
        if (a[i] >= a[child]) {
            break;
        }
        swap(a[i], a[child]);
        i = child;
    }
}

//@ op Patient arrives | value=85 | O(log n) | Add at the end, then let it climb
void insert(int value) {
    if (n == MAX) {
        cout << "The heap is full." << endl;
        return;
    }
    a[n] = value;
    n++;
    siftUp(n - 1);
}

//@ op Doctor takes the next | | O(log n) | The last value jumps to the top and sinks
int takeMax() {
    if (n == 0) {
        cout << "Nobody is waiting." << endl;
        return -1;
    }
    int best = a[0];
    n--;
    a[0] = a[n];
    siftDown(0, n);
    return best;
}

//@ op Make any line a heap | | O(n) | Start at the last parent and go back to the root
void buildHeap() {
    for (int i = n / 2 - 1; i >= 0; i--) {
        siftDown(i, n);
    }
}

//@ op Heap sort | | O(n log n) | Keep swapping the largest to the end
void heapSort() {
    buildHeap();
    for (int end = n - 1; end > 0; end--) {
        swap(a[0], a[end]);
        siftDown(0, end);
    }
}

int main() {
    insert(85);
    cout << takeMax() << " ";
    heapSort();
    for (int i = 0; i < n; i++) cout << a[i] << " ";
    return 0;
}
