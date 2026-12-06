//@ name Circular list
//@ family linked
//@ about The last node points back to the first. One pointer, tail, is enough: the head is always tail->next.
//@ used Turns in a board game, sharing the processor between programs
#include <iostream>
using namespace std;

struct Node {
    int data;
    Node* next;
    Node(int d) : data(d), next(nullptr) {}
};

Node* tail = nullptr;

//@ op Add a sign | value=8 | O(1) | Link it between tail and head
void addTail(int value) {
    Node* node = new Node(value);
    if (tail == nullptr) {
        node->next = node;
        tail = node;
        return;
    }
    node->next = tail->next;
    tail->next = node;
    tail = node;
}

//@ op Remove the first | | O(1) | tail skips over it
void removeHead() {
    if (tail == nullptr) {
        cout << "The list is empty." << endl;
        return;
    }
    Node* head = tail->next;
    if (head == tail) {
        tail = nullptr;
    } else {
        tail->next = head->next;
    }
    delete head;
}

//@ op Josephus | k=3 | O(n k) | Everyone stands in a circle and every k-th one leaves. Who is left?
int josephus(int k) {
    Node* cur = tail;
    while (cur->next != cur) {
        for (int i = 1; i < k; i++) {
            cur = cur->next;
        }
        Node* out = cur->next;
        cur->next = out->next;
        if (out == tail) {
            tail = cur;
        }
        delete out;
    }
    return cur->data;
}

//@ setup
void setup() {
    for (int v = 1; v <= 7; v++) {
        addTail(v);
    }
}

int main() {
    setup();
    cout << josephus(3);
    return 0;
}
