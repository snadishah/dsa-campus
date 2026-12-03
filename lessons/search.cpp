//@ name Binary search
//@ family linear
//@ about If the values are sorted, look at the middle one. Half of the array can be thrown away at once. A million values need only about 20 looks.
//@ used Finding a word in a dictionary, git bisect, looking up a price
//@ edit a n
//@ view boxes a n
#include <iostream>
using namespace std;

const int MAX = 15;
int a[MAX] = {3, 8, 12, 17, 21, 26, 33, 38, 44, 51, 59, 64, 72, 80, 91};
int n = 15;

//@ op Binary search | key=64 | O(log n) | Halve the range every time
int binarySearch(int key) {
    int low = 0;
    int high = n - 1;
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

//@ op One by one | key=64 | O(n) | The slow way, to compare
int linearSearch(int key) {
    for (int i = 0; i < n; i++) {
        if (a[i] == key) {
            return i;
        }
    }
    return -1;
}

//@ op Where would it go? | key=40 | O(log n) | Where would this key go?
int lowerBound(int key) {
    int low = 0;
    int high = n;
    while (low < high) {
        int mid = (low + high) / 2;
        if (a[mid] < key) {
            low = mid + 1;
        } else {
            high = mid;
        }
    }
    return low;
}

int main() {
    cout << binarySearch(64) << " " << linearSearch(64) << " " << lowerBound(40);
    return 0;
}
