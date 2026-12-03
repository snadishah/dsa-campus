// heap.h - a binary min-heap stored in an array.
// Parent of i is (i-1)/2, children are 2i+1 and 2i+2. The smallest item is
// always at index 0. Push and pop move along one root-to-leaf path: O(log n).
#pragma once
#include "vec.h"

template <class T>                      // T needs operator<
class MinHeap {
    Vec<T> a;

    void siftUp(int i) {
        while (i > 0 && a[i] < a[(i - 1) / 2]) {
            std::swap(a[i], a[(i - 1) / 2]);
            swaps++;
            i = (i - 1) / 2;
        }
    }
    void siftDown(int i) {
        while (true) {
            int small = i, l = 2 * i + 1, r = 2 * i + 2;
            if (l < a.size() && a[l] < a[small]) small = l;
            if (r < a.size() && a[r] < a[small]) small = r;
            if (small == i) return;
            std::swap(a[i], a[small]);
            swaps++;
            i = small;
        }
    }

public:
    long pushes = 0, pops = 0, swaps = 0;

    int size() const { return a.size(); }
    bool empty() const { return a.empty(); }
    const T& top() const { return a[0]; }
    const T& at(int i) const { return a[i]; }
    void push(const T& x) { a.push(x); pushes++; siftUp(a.size() - 1); }
    T pop() {
        T best = a[0];
        T last = a.pop();
        pops++;
        if (!a.empty()) { a[0] = last; siftDown(0); }
        return best;
    }
    void clear() { a.clear(); }
};
