//@ name Remove from a list
//@ topic singly
//@ level 2
//@ about Write `removeValue`. It takes the **first** node with this value out of the list and deletes it. If the value is not there, nothing happens.
//@ hint The head is a special case. For all others, stop at the node **before** the one that you remove.
//@ watch head
//@ make addTail(?) 0-6
//@ try removeValue(?)
#include <iostream>
using namespace std;

struct Node {
    int data;
    Node* next;
    Node(int d) : data(d), next(nullptr) {}
};
Node* head = nullptr;

//@ op addTail | value=10
void addTail(int value) {
    Node* node = new Node(value);
    if (head == nullptr) {
        head = node;
        return;
    }
    Node* cur = head;
    while (cur->next != nullptr) {
        cur = cur->next;
    }
    cur->next = node;
}

//@ write removeValue
//@ op removeValue | value=10
void removeValue(int value) {
    if (head == nullptr) {
        return;
    }
    if (head->data == value) {
        Node* old = head;
        head = head->next;
        delete old;
        return;
    }
    Node* cur = head;
    while (cur->next != nullptr && cur->next->data != value) {
        cur = cur->next;
    }
    if (cur->next != nullptr) {
        Node* old = cur->next;
        cur->next = old->next;
        delete old;
    }
}

int main() {
    return 0;
}
