//@ name Insert into an array
//@ topic array
//@ level 1
//@ about Write `insertAt`. It puts `value` at place `index`. Everything from there on moves one place to the right, and `n` grows by one.
//@ hint Begin at the **end**. If you begin at the front, you write over values that you still need.
//@ view boxes a n
//@ watch a:n
//@ make add(?) 0-6
//@ try insertAt(+, ?)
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

//@ write insertAt
//@ op insertAt | index=0 value=99
void insertAt(int index, int value) {
    for (int i = n; i > index; i--) {
        a[i] = a[i - 1];
    }
    a[index] = value;
    n++;
}

int main() {
    return 0;
}
