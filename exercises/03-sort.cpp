//@ name Sort an array
//@ topic sorting
//@ level 1
//@ about Write `sort`. Afterwards the values of `a` must stand from small to big. You may use any method.
//@ hint Bubble sort is the shortest: compare neighbours, swap them if they are in the wrong order, and repeat `n` times.
//@ view bars a n
//@ watch a:n
//@ make add(?) 0-8
//@ try sort()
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

//@ write sort
//@ op sort |
void sort() {
    for (int i = 1; i < n; i++) {
        int key = a[i];
        int j = i;
        while (j > 0 && a[j - 1] > key) {
            a[j] = a[j - 1];
            j--;
        }
        a[j] = key;
    }
}

int main() {
    return 0;
}
