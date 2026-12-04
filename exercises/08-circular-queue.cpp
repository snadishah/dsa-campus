//@ name A circular queue
//@ topic queue
//@ level 2
//@ about Write `enqueue` and `dequeue`. The boxes must be used again: after box 4 comes box 0. `enqueue` on a full queue returns false. `dequeue` on an empty queue returns -1.
//@ hint `count` tells how many are inside. The next free box is `(front + count) % SIZE`.
//@ view ring q front count
//@ watch count
//@ tries 26
//@ try enqueue(?)
//@ try enqueue(?)
//@ try dequeue()
#include <iostream>
using namespace std;

const int SIZE = 5;
int q[SIZE];
int front = 0;
int count = 0;

//@ write enqueue
//@ op enqueue | value=10
bool enqueue(int value) {
    if (count == SIZE) {
        return false;
    }
    q[(front + count) % SIZE] = value;
    count++;
    return true;
}

//@ write dequeue
//@ op dequeue |
int dequeue() {
    if (count == 0) {
        return -1;
    }
    int value = q[front];
    front = (front + 1) % SIZE;
    count--;
    return value;
}

int main() {
    return 0;
}
