//@ name Insert into a heap
//@ topic heap
//@ level 2
//@ about Write `insert` for a max heap. Put `value` at the end of the array, and let it rise while it is bigger than its parent.
//@ hint The parent of place `i` is `(i - 1) / 2`. Stop at place 0.
//@ view heap a n
//@ watch a:n
//@ make insert(?) 0-7
//@ try insert(?)
#include <iostream>
using namespace std;

const int MAX = 15;
int a[MAX];
int n = 0;

//@ write insert
//@ op insert | value=40
void insert(int value) {
    a[n] = value;
    int i = n;
    n++;
    while (i > 0 && a[(i - 1) / 2] < a[i]) {
        swap(a[(i - 1) / 2], a[i]);
        i = (i - 1) / 2;
    }
}

int main() {
    return 0;
}
