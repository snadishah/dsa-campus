//@ name Linked list tricks
//@ family linked
//@ about Famous questions about linked lists. Most of them are solved with two pointers that walk at different speeds, or on two lists at the same time.
//@ used Finding loops in memory, merging sorted files, job interviews
#include <iostream>
using namespace std;

struct Node {
    int data;
    Node* next;
    Node(int d) : data(d), next(nullptr) {}
};

Node* head = nullptr;
Node* other = nullptr;
Node* tail = nullptr;

Node* build(int a, int b, int c, int d, int e, int f, int g) {
    int v[7] = {a, b, c, d, e, f, g};
    Node* first = nullptr;
    for (int i = 6; i >= 0; i--) {
        if (v[i] > 0) {
            Node* p = new Node(v[i]);
            p->next = first;
            first = p;
        }
    }
    return first;
}

//@ op N-th from the end | k=2 | O(n) | fast starts k nodes ahead; when it falls off the end, slow is there
int fromEnd(int k) {
    if (k < 1) {
        cout << "k must be 1 or more" << endl;
        return -1;
    }
    Node* fast = head;
    for (int i = 0; i < k; i++) {
        if (fast == nullptr) {
            cout << "The list has fewer than " << k << " nodes" << endl;
            return -1;
        }
        fast = fast->next;
    }
    Node* slow = head;
    while (fast != nullptr) {
        slow = slow->next;
        fast = fast->next;
    }
    cout << slow->data << endl;
    return slow->data;
}

//@ op Remove duplicates | | O(n) | In a sorted list, equal values stand next to each other
void removeDuplicates() {
    Node* cur = head;
    while (cur != nullptr && cur->next != nullptr) {
        if (cur->next->data == cur->data) {
            Node* gone = cur->next;
            cur->next = gone->next;
            delete gone;
        } else {
            cur = cur->next;
        }
    }
}

//@ op Merge two sorted lists | | O(n + m) | Always take the smaller of the two first nodes
void mergeLists() {
    Node* a = head;
    Node* b = other;
    Node* first = nullptr;
    Node* last = nullptr;
    while (a != nullptr && b != nullptr) {
        Node* pick = nullptr;
        if (a->data <= b->data) {
            pick = a;
            a = a->next;
        } else {
            pick = b;
            b = b->next;
        }
        if (last == nullptr) {
            first = pick;
        } else {
            last->next = pick;
        }
        last = pick;
    }
    Node* rest = b;
    if (a != nullptr) {
        rest = a;
    }
    if (last == nullptr) {
        first = rest;
    } else {
        last->next = rest;
    }
    head = first;
    other = nullptr;
}

//@ quiet Join the last node back to node number "at", so that the list goes round in a loop.
void makeLoop(int at) {
    tail = head;
    Node* target = nullptr;
    int i = 0;
    while (tail != nullptr && tail->next != nullptr) {
        if (i == at) {
            target = tail;
        }
        tail = tail->next;
        i++;
    }
    if (i == at) {
        target = tail;
    }
    if (tail != nullptr) {
        tail->next = target;
    }
}

//@ quiet Cut the loop again.
void cutLoop() {
    if (tail != nullptr) {
        tail->next = nullptr;
    }
    tail = nullptr;
}

//@ op Find a loop (Floyd) | at=2 | O(n) | slow takes 1 step, fast takes 2. If they ever meet, there is a loop
bool hasLoop(int at) {
    makeLoop(at);
    Node* slow = head;
    Node* fast = head;
    bool found = false;
    while (fast != nullptr && fast->next != nullptr) {
        slow = slow->next;
        fast = fast->next->next;
        if (slow == fast) {
            found = true;
            break;
        }
    }
    if (found) {
        cout << "There is a loop" << endl;
    } else {
        cout << "No loop" << endl;
    }
    cutLoop();
    return found;
}

//@ setup
void setup() {
    head = build(10, 20, 20, 30, 40, 40, 50);
    other = build(15, 25, 35, 0, 0, 0, 0);
}

int main() {
    setup();
    fromEnd(2);
    removeDuplicates();
    mergeLists();
    hasLoop(2);
    hasLoop(-1);
    for (Node* p = head; p != nullptr; p = p->next) cout << p->data << " ";
    return 0;
}
