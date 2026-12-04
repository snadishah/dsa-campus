//@ name Binary search
//@ topic search
//@ level 1
//@ about Write `binarySearch`. The array is sorted. Return the index of `key`, or -1 if it is not there.
//@ hint Keep `low` and `high`. The loop goes on while `low <= high`, because one value that is left must also be looked at.
//@ view boxes a n
//@ watch a:n
//@ make add(?) 0-9
//@ numbers sorted different
//@ try binarySearch(?)
#include <iostream>
using namespace std;

const int MAX = 12;
int a[MAX];
int n = 0;

//@ op Add | value=5
void add(int value) {
    a[n] = value;
    n++;
}

//@ write binarySearch
//@ op binarySearch | key=30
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

int main() {
    return 0;
}
