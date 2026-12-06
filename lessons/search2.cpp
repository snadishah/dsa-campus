//@ name More searching
//@ family linear
//@ about Four more ways to find a value in a sorted array. Each one has its own idea of where to look next.
//@ used Jump search on slow disks, interpolation search in a phone book, exponential search when the end is not known
//@ edit a n
//@ view boxes a n
#include <iostream>
using namespace std;

const int MAX = 15;
int a[MAX] = {2, 5, 9, 14, 18, 23, 27, 31, 36, 42, 47, 53, 58, 64, 70};
int n = 15;

//@ op Jump search | key=47 | O(√n) | Jump ahead block by block, then look inside one block
int jumpSearch(int key) {
    int step = 1;
    while (step * step < n) {
        step++;
    }
    int prev = 0;
    int i = step - 1;
    while (i < n - 1 && a[i] < key) {
        prev = i + 1;
        i = i + step;
    }
    if (i > n - 1) {
        i = n - 1;
    }
    for (int k = prev; k <= i; k++) {
        if (a[k] == key) {
            return k;
        }
    }
    return -1;
}

//@ op Interpolation | key=47 | O(log log n) | Guess the place from the size of the key, like opening a dictionary near the right letter
int interpolationSearch(int key) {
    int low = 0;
    int high = n - 1;
    while (low <= high && key >= a[low] && key <= a[high]) {
        if (a[high] == a[low]) {
            if (a[low] == key) {
                return low;
            }
            return -1;
        }
        int at = low + (key - a[low]) * (high - low) / (a[high] - a[low]);
        if (a[at] == key) {
            return at;
        }
        if (a[at] < key) {
            low = at + 1;
        } else {
            high = at - 1;
        }
    }
    return -1;
}

//@ op Exponential | key=58 | O(log n) | Double the range until the key fits in it, then do binary search there
int exponentialSearch(int key) {
    if (n == 0) {
        return -1;
    }
    if (a[0] == key) {
        return 0;
    }
    int i = 1;
    while (i < n && a[i] <= key) {
        i = i * 2;
    }
    int low = i / 2;
    int high = i;
    if (high > n - 1) {
        high = n - 1;
    }
    while (low <= high) {
        int mid = (low + high) / 2;
        if (a[mid] == key) {
            return mid;
        }
        if (a[mid] < key) {
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    return -1;
}

//@ op Ternary | key=31 | O(log n) | Two cuts make three parts; keep the one that can hold the key
int ternarySearch(int key) {
    int low = 0;
    int high = n - 1;
    while (low <= high) {
        int m1 = low + (high - low) / 3;
        int m2 = high - (high - low) / 3;
        if (a[m1] == key) {
            return m1;
        }
        if (a[m2] == key) {
            return m2;
        }
        if (key < a[m1]) {
            high = m1 - 1;
        } else if (key > a[m2]) {
            low = m2 + 1;
        } else {
            low = m1 + 1;
            high = m2 - 1;
        }
    }
    return -1;
}

int main() {
    cout << jumpSearch(47) << " " << interpolationSearch(47) << " " << exponentialSearch(58) << " " << ternarySearch(31);
    cout << " " << jumpSearch(4) << " " << interpolationSearch(71) << " " << exponentialSearch(2) << " " << ternarySearch(70);
    return 0;
}
