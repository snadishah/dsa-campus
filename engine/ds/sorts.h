// sorts.h - twelve ways to sort, each written once.
//
// They work on a "tape" that answers questions about its items. The race uses a
// tape that writes down every comparison and every move. The stopwatch uses a
// tape that does nothing extra, so it measures only the algorithm.
#pragma once
#include "vec.h"

struct PlainTape {
    Vec<int>& a;
    int size() const { return a.size(); }
    int at(int i) const { return a[i]; }
    bool less(int x, int y, int, int) const { return x < y; }       // x and y were read at these two places
    void put(int i, int v) { a[i] = v; }
    void swap(int i, int j) { int t = a[i]; a[i] = a[j]; a[j] = t; }
};

struct TapeOp { char kind; int i, j; };                             // c = compared i and j, s = swapped i and j, p = put value j at i
struct RecordingTape {
    Vec<int> a;
    Vec<TapeOp> ops;
    int size() const { return a.size(); }
    int at(int i) const { return a[i]; }
    bool less(int x, int y, int i, int j) { ops.push(TapeOp{'c', i, j}); return x < y; }
    void put(int i, int v) { ops.push(TapeOp{'p', i, v}); a[i] = v; }
    void swap(int i, int j) { ops.push(TapeOp{'s', i, j}); std::swap(a[i], a[j]); }
};

// Neighbours that are in the wrong order change places, again and again.
template <class T> void bubbleSort(T& t) {
    for (int end = t.size() - 1; end > 0; end--) {
        bool swapped = false;
        for (int i = 0; i < end; i++) if (t.less(t.at(i + 1), t.at(i), i + 1, i)) { t.swap(i, i + 1); swapped = true; }
        if (!swapped) return;                                       // already in order
    }
}

// Find the smallest of what is left and put it next.
template <class T> void selectionSort(T& t) {
    for (int i = 0; i + 1 < t.size(); i++) {
        int small = i;
        for (int k = i + 1; k < t.size(); k++) if (t.less(t.at(k), t.at(small), k, small)) small = k;
        if (small != i) t.swap(i, small);
    }
}

// Take the next item and slide it down to its place.
template <class T> void insertionSort(T& t) {
    for (int i = 1; i < t.size(); i++)
        for (int k = i; k > 0 && t.less(t.at(k), t.at(k - 1), k, k - 1); k--) t.swap(k, k - 1);
}

// Sort both halves, then merge them like two lines at one counter.
template <class T> void mergeSort(T& t, int lo, int hi, Vec<int>& spare) {     // hi is not included
    if (hi - lo < 2) return;
    int mid = (lo + hi) / 2;
    mergeSort(t, lo, mid, spare);
    mergeSort(t, mid, hi, spare);
    for (int i = lo; i < hi; i++) spare[i] = t.at(i);
    int l = lo, r = mid;
    for (int i = lo; i < hi; i++) {
        bool right = l == mid || (r < hi && t.less(spare[r], spare[l], r, l));
        t.put(i, right ? spare[r++] : spare[l++]);
    }
}
template <class T> void mergeSort(T& t) { Vec<int> spare; spare.resize(t.size()); mergeSort(t, 0, t.size(), spare); }

// Choose a pivot, put smaller items on its left and bigger ones on its right, repeat on both sides.
template <class T> void quickSort(T& t, int lo, int hi) {                       // hi is included
    while (lo < hi) {
        t.swap((lo + hi) / 2, hi);                                  // the middle item is the pivot
        int pivot = t.at(hi), wall = lo;
        for (int i = lo; i < hi; i++) if (t.less(t.at(i), pivot, i, hi)) { if (i != wall) t.swap(i, wall); wall++; }
        t.swap(wall, hi);
        if (wall - lo < hi - wall) { quickSort(t, lo, wall - 1); lo = wall + 1; }       // the smaller side first keeps the stack short
        else { quickSort(t, wall + 1, hi); hi = wall - 1; }
    }
}
template <class T> void quickSort(T& t) { quickSort(t, 0, t.size() - 1); }

// Build a max-heap, then move the biggest item to the end, again and again.
template <class T> void sink(T& t, int i, int n) {
    while (true) {
        int big = i, l = 2 * i + 1, r = l + 1;
        if (l < n && t.less(t.at(big), t.at(l), big, l)) big = l;
        if (r < n && t.less(t.at(big), t.at(r), big, r)) big = r;
        if (big == i) return;
        t.swap(i, big);
        i = big;
    }
}
template <class T> void heapSort(T& t) {
    for (int i = t.size() / 2 - 1; i >= 0; i--) sink(t, i, t.size());
    for (int end = t.size() - 1; end > 0; end--) { t.swap(0, end); sink(t, 0, end); }
}

// Insertion sort on items far apart first, then on closer ones. The gap halves every round.
template <class T> void shellSort(T& t) {
    for (int gap = t.size() / 2; gap > 0; gap /= 2)
        for (int i = gap; i < t.size(); i++)
            for (int k = i; k >= gap && t.less(t.at(k), t.at(k - gap), k, k - gap); k -= gap) t.swap(k, k - gap);
}

// Bubble sort with a gap that shrinks every round, so small items at the end move fast.
template <class T> void combSort(T& t) {
    int gap = t.size();
    bool swapped = true;
    while (gap > 1 || swapped) {
        gap = gap * 10 / 13;
        if (gap < 1) gap = 1;
        swapped = false;
        for (int i = 0; i + gap < t.size(); i++) if (t.less(t.at(i + gap), t.at(i), i + gap, i)) { t.swap(i, i + gap); swapped = true; }
    }
}

// Bubble sort that goes to the right, then back to the left.
template <class T> void cocktailSort(T& t) {
    int start = 0, end = t.size() - 1;
    bool swapped = true;
    while (swapped) {
        swapped = false;
        for (int i = start; i < end; i++) if (t.less(t.at(i + 1), t.at(i), i + 1, i)) { t.swap(i, i + 1); swapped = true; }
        end--;
        for (int i = end; i > start; i--) if (t.less(t.at(i), t.at(i - 1), i, i - 1)) { t.swap(i - 1, i); swapped = true; }
        start++;
    }
}

// Step back while the item before is bigger, then walk on.
template <class T> void gnomeSort(T& t) {
    int at = 0;
    while (at < t.size()) {
        if (at == 0 || !t.less(t.at(at), t.at(at - 1), at, at - 1)) at++;
        else { t.swap(at - 1, at); at--; }
    }
}

// Compare the pairs 1-2, 3-4 ..., then 0-1, 2-3 ..., until nothing changes.
template <class T> void oddEvenSort(T& t) {
    bool sorted = false;
    while (!sorted) {
        sorted = true;
        for (int first = 1; first >= 0; first--)
            for (int i = first; i + 1 < t.size(); i += 2) if (t.less(t.at(i + 1), t.at(i), i + 1, i)) { t.swap(i, i + 1); sorted = false; }
    }
}

// Sort by the last digit, then by the tens digit, and so on. It never compares two items.
template <class T> void radixSort(T& t) {
    int n = t.size(), big = 0;
    for (int i = 0; i < n; i++) if (t.at(i) > big) big = t.at(i);
    Vec<int> out;
    out.resize(n);
    for (long long place = 1; big / place > 0; place *= 10) {
        int count[10] = {0};
        for (int i = 0; i < n; i++) count[t.at(i) / place % 10]++;
        for (int d = 1; d < 10; d++) count[d] += count[d - 1];
        for (int i = n - 1; i >= 0; i--) out[--count[t.at(i) / place % 10]] = t.at(i);
        for (int i = 0; i < n; i++) t.put(i, out[i]);
    }
}

template <class T> void sortWith(int which, T& t) {
    switch (which) {
        case 0: bubbleSort(t); break;
        case 1: selectionSort(t); break;
        case 2: insertionSort(t); break;
        case 3: mergeSort(t); break;
        case 4: quickSort(t); break;
        case 5: heapSort(t); break;
        case 6: shellSort(t); break;
        case 7: combSort(t); break;
        case 8: cocktailSort(t); break;
        case 9: gnomeSort(t); break;
        case 10: oddEvenSort(t); break;
        default: radixSort(t); break;
    }
}
