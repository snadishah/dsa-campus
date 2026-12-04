//@ name Add at the end of a list
//@ topic singly
//@ level 1
//@ about Write `addTail`. It makes a new node with `value` and puts it at the end of the list.
//@ hint Two cases: if the list is empty, the new node is the head. If not, walk until `next` is null.
//@ watch head
//@ make addHead(?) 0-4
//@ try addTail(?)
#include <iostream>
using namespace std;

struct Node {
    int data;
    Node* next;
    Node(int d) : data(d), next(nullptr) {}
};
Node* head = nullptr;

//@ op addHead | value=10
void addHead(int value) {
    Node* node = new Node(value);
    node->next = head;
    head = node;
}

//@ write addTail
//@ op addTail | value=50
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

int main() {
    return 0;
}
