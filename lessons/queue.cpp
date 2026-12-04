//@ name Circular queue
//@ family linear
//@ about First in, first out, like a line at a counter. When rear reaches the end of the array it wraps back to 0, so no space is wasted.
//@ used Print jobs, keyboard input, music streaming buffers
//@ view ring q front rear
#include <iostream>
using namespace std;

const int SIZE = 8;
int q[SIZE];
int front = -1;
int rear = -1;

bool isFull() {
    return (rear + 1) % SIZE == front;
}

bool isEmpty() {
    return front == -1;
}

//@ op Student joins | value=80 | O(1) | Join at the rear
void enqueue(int value) {
    if (isFull()) {
        cout << "Queue is full" << endl;
        return;
    }
    if (isEmpty()) {
        front = 0;
    }
    rear = (rear + 1) % SIZE;
    q[rear] = value;
}

//@ op Serve next | | O(1) | Leave from the front
int dequeue() {
    if (isEmpty()) {
        cout << "Queue is empty" << endl;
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

//@ setup
void setup() {
    for (int i = 1; i <= 7; i++) {
        enqueue(i * 10);
    }
    dequeue();
    dequeue();
    dequeue();
}

int main() {
    setup();
    enqueue(70);
    enqueue(80);
    enqueue(90);
    cout << front << rear << dequeue();
    return 0;
}
