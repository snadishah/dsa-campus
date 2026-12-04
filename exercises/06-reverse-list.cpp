//@ name Turn a list around
//@ topic singly
//@ level 3
//@ about Write `reverse`. The last node becomes the first, and every arrow points the other way. Do not make new nodes.
//@ hint You need three pointers: `prev`, `cur` and `after`. Save `cur->next` before you change it.
//@ watch head
//@ make addTail(?) 0-6
//@ numbers different
//@ try reverse()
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

//@ write reverse
//@ op reverse |
void reverse() {
    Node* prev = nullptr;
    Node* cur = head;
    while (cur != nullptr) {
        Node* after = cur->next;
        cur->next = prev;
        prev = cur;
        cur = after;
    }
    head = prev;
}

int main() {
    return 0;
}
