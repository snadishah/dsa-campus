//@ name Singly linked list
//@ family linked
//@ about Every node holds a value and the address of the next node. Adding at the head is instant, but to reach the middle you must walk there.
//@ used Playlists, the chains inside a hash table, free memory lists
#include <iostream>
using namespace std;

struct Node {
    int data;
    Node* next;
    Node(int d) : data(d), next(nullptr) {}
};

Node* head = nullptr;

//@ op Add at the start | value=5 | O(1) | The new node points at the old head
void addHead(int value) {
    Node* node = new Node(value);
    node->next = head;
    head = node;
}

//@ op Add at the end | value=60 | O(n) | Walk to the last node first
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

//@ op Remove a sign | value=30 | O(n) | Join its two neighbours, then free it
void removeValue(int value) {
    Node* prev = nullptr;
    Node* cur = head;
    while (cur != nullptr && cur->data != value) {
        prev = cur;
        cur = cur->next;
    }
    if (cur == nullptr) {
        cout << value << " is not in the list." << endl;
        return;
    }
    if (prev == nullptr) {
        head = cur->next;
    } else {
        prev->next = cur->next;
    }
    delete cur;
}

//@ op Turn the trail around | | O(n) | Turn every arrow around
void reverse() {
    Node* prev = nullptr;
    Node* cur = head;
    while (cur != nullptr) {
        Node* next = cur->next;
        cur->next = prev;
        prev = cur;
        cur = next;
    }
    head = prev;
}

//@ op Find the middle | | O(n) | One pointer moves twice as fast as the other
int middle() {
    Node* slow = head;
    Node* fast = head;
    while (fast != nullptr && fast->next != nullptr) {
        slow = slow->next;
        fast = fast->next->next;
    }
    return slow->data;
}

//@ op Lose a sign (a bug) | | a bug | Move head without saving it. What happens to the first node?
void leak() {
    head = head->next;
}

//@ setup
void setup() {
    for (int v = 50; v >= 10; v -= 10) {
        addHead(v);
    }
}

int main() {
    setup();
    addTail(60);
    removeValue(30);
    reverse();
    for (Node* p = head; p != nullptr; p = p->next) cout << p->data << " ";
    cout << middle();
    return 0;
}
