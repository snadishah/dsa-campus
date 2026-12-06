//@ name Deque
//@ family linear
//@ about A double-ended queue. Values can join and leave at both ends, so it is a queue and a stack at the same time. Like the circular queue, it wraps around the array.
//@ used The history of a browser tab, the undo list of an editor, sharing work between processor cores
//@ view ring q front rear
#include <iostream>
using namespace std;

const int SIZE = 8;
int q[SIZE];
int front = -1;
int rear = -1;

bool isEmpty() {
    return front == -1;
}
bool isFull() {
    return !isEmpty() && (rear + 1) % SIZE == front;
}

//@ op Join at the front | value=5 | O(1) | front moves one box back, around the end if needed
void pushFront(int value) {
    if (isFull()) {
        cout << "Deque is full" << endl;
        return;
    }
    if (isEmpty()) {
        front = 0;
        rear = 0;
    } else {
        front = (front - 1 + SIZE) % SIZE;
    }
    q[front] = value;
}

//@ op Join at the back | value=60 | O(1) | rear moves one box on, around the end if needed
void pushBack(int value) {
    if (isFull()) {
        cout << "Deque is full" << endl;
        return;
    }
    if (isEmpty()) {
        front = 0;
        rear = 0;
    } else {
        rear = (rear + 1) % SIZE;
    }
    q[rear] = value;
}

//@ op Leave at the front | | O(1) | Take the value at front
int popFront() {
    if (isEmpty()) {
        cout << "Deque is empty" << endl;
        return -1;
    }
    int value = q[front];
    q[front] = 0;
    if (front == rear) {
        front = -1;
        rear = -1;
    } else {
        front = (front + 1) % SIZE;
    }
    return value;
}

//@ op Leave at the back | | O(1) | Take the value at rear
int popBack() {
    if (isEmpty()) {
        cout << "Deque is empty" << endl;
        return -1;
    }
    int value = q[rear];
    q[rear] = 0;
    if (front == rear) {
        front = -1;
        rear = -1;
    } else {
        rear = (rear - 1 + SIZE) % SIZE;
    }
    return value;
}

//@ setup
void setup() {
    pushBack(20);
    pushBack(30);
    pushBack(40);
    pushFront(10);
}

int main() {
    setup();
    pushFront(5);
    pushBack(50);
    cout << popFront() << " " << popBack() << " " << popBack() << " ";
    for (int v = 1; v <= 9; v++) pushFront(v);
    cout << front << " " << rear;
    return 0;
}
