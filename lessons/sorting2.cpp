//@ name More sorting
//@ family linear
//@ about Seven more ways to sort. Some make bubble sort smarter, one uses a heap, and radix sort never compares two values at all.
//@ used Shell sort in small devices, heap sort when there is no spare memory, radix sort for dates and phone numbers
//@ edit a n
//@ fresh
//@ view bars a n
#include <iostream>
using namespace std;

const int MAX = 14;
int a[MAX] = {35, 12, 44, 7, 29, 18, 40, 3, 25, 31};
int n = 10;

//@ op Shell | | O(n^1.5) | Insertion sort on values far apart first, then on closer ones
void shellSort() {
    for (int gap = n / 2; gap > 0; gap = gap / 2) {
        for (int i = gap; i < n; i++) {
            int key = a[i];
            int j = i;
            while (j >= gap && a[j - gap] > key) {
                a[j] = a[j - gap];
                j = j - gap;
            }
            a[j] = key;
        }
    }
}

//@ op Comb | | O(n²) | Bubble sort with a gap that shrinks every round
void combSort() {
    int gap = n;
    bool swapped = true;
    while (gap > 1 || swapped) {
        gap = gap * 10 / 13;
        if (gap < 1) {
            gap = 1;
        }
        swapped = false;
        for (int i = 0; i + gap < n; i++) {
            if (a[i] > a[i + gap]) {
                swap(a[i], a[i + gap]);
                swapped = true;
            }
        }
    }
}

//@ op Cocktail shaker | | O(n²) | Bubble sort that goes to the right, then back to the left
void cocktailSort() {
    int start = 0;
    int end = n - 1;
    bool swapped = true;
    while (swapped) {
        swapped = false;
        for (int i = start; i < end; i++) {
            if (a[i] > a[i + 1]) {
                swap(a[i], a[i + 1]);
                swapped = true;
            }
        }
        end--;
        for (int i = end; i > start; i--) {
            if (a[i - 1] > a[i]) {
                swap(a[i - 1], a[i]);
                swapped = true;
            }
        }
        start++;
    }
}

//@ op Gnome | | O(n²) | Step back while the value before is bigger
void gnomeSort() {
    int at = 0;
    while (at < n) {
        if (at == 0 || a[at - 1] <= a[at]) {
            at++;
        } else {
            swap(a[at - 1], a[at]);
            at--;
        }
    }
}

//@ op Odd-even | | O(n²) | Compare the pairs 1-2, 3-4 ..., then 0-1, 2-3 ...
void oddEvenSort() {
    bool sorted = false;
    while (!sorted) {
        sorted = true;
        for (int i = 1; i + 1 < n; i += 2) {
            if (a[i] > a[i + 1]) {
                swap(a[i], a[i + 1]);
                sorted = false;
            }
        }
        for (int i = 0; i + 1 < n; i += 2) {
            if (a[i] > a[i + 1]) {
                swap(a[i], a[i + 1]);
                sorted = false;
            }
        }
    }
}

void siftDown(int parent, int end) {
    while (2 * parent + 1 < end) {
        int child = 2 * parent + 1;
        if (child + 1 < end && a[child + 1] > a[child]) {
            child++;
        }
        if (a[parent] >= a[child]) {
            return;
        }
        swap(a[parent], a[child]);
        parent = child;
    }
}

//@ op Heap | | O(n log n) | Make a max-heap, then move its top to the end, again and again
void heapSort() {
    for (int i = n / 2 - 1; i >= 0; i--) {
        siftDown(i, n);
    }
    for (int end = n - 1; end > 0; end--) {
        swap(a[0], a[end]);
        siftDown(0, end);
    }
}

//@ op Radix | | O(d · n) | Sort by the last digit, then by the tens digit
void radixSort() {
    for (int place = 1; place < 100; place = place * 10) {
        int count[10] = {0};
        int out[MAX];
        for (int i = 0; i < n; i++) {
            count[a[i] / place % 10]++;
        }
        for (int d = 1; d < 10; d++) {
            count[d] += count[d - 1];
        }
        for (int i = n - 1; i >= 0; i--) {
            int d = a[i] / place % 10;
            count[d]--;
            out[count[d]] = a[i];
        }
        for (int i = 0; i < n; i++) {
            a[i] = out[i];
        }
    }
}

int main() {
    radixSort();
    for (int i = 0; i < n; i++) cout << a[i] << " ";
    return 0;
}
