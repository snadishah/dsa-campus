//@ name Doubly linked list
//@ family linked
//@ about Each node knows the one before it as well as the one after it. You can walk both ways and remove the last node at once, for the price of one more pointer.
//@ used Browser history, next and previous song, text editors
#include <iostream>
using namespace std;

struct Node {
    int data;
    Node* prev;
    Node* next;
    Node(int d) : data(d), prev(nullptr), next(nullptr) {}
};

Node* head = nullptr;
Node* tail = nullptr;

//@ op Add at the start | value=5 | O(1) | Two new links
void addHead(int value) {
    Node* node = new Node(value);
    if (head == nullptr) {
        head = tail = node;
        return;
    }
    node->next = head;
    head->prev = node;
    head = node;
}

//@ op Add at the end | value=50 | O(1) | No walking, tail is known
void addTail(int value) {
    Node* node = new Node(value);
    if (tail == nullptr) {
        head = tail = node;
        return;
    }
    node->prev = tail;
    tail->next = node;
    tail = node;
}

//@ op Remove the last | | O(1) | tail->prev is right there
void removeTail() {
    if (tail == nullptr) {
        cout << "The list is empty." << endl;
        return;
    }
    Node* old = tail;
    tail = tail->prev;
    if (tail == nullptr) {
        head = nullptr;
    } else {
        tail->next = nullptr;
    }
    delete old;
}

//@ op Remove a sign | value=20 | O(n) | Join its two neighbours
void removeValue(int value) {
    Node* cur = head;
    while (cur != nullptr && cur->data != value) {
        cur = cur->next;
    }
    if (cur == nullptr) {
        cout << value << " is not in the list." << endl;
        return;
    }
    if (cur->prev != nullptr) {
        cur->prev->next = cur->next;
    } else {
        head = cur->next;
    }
    if (cur->next != nullptr) {
        cur->next->prev = cur->prev;
    } else {
        tail = cur->prev;
    }
    delete cur;
}

//@ setup
void setup() {
    for (int v = 10; v <= 40; v += 10) {
        addTail(v);
    }
}

int main() {
    setup();
    addHead(5);
    removeTail();
    removeValue(20);
    for (Node* p = tail; p != nullptr; p = p->prev) cout << p->data << " ";
    return 0;
}
