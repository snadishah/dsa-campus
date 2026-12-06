//@ name Hash table, chaining
//@ family hashing
//@ about key % 7 tells you which bucket to look in, so you skip everything else. Keys that land in the same bucket form a short linked list.
//@ used Phone contacts, counting words, the variable names in this very app
#include <iostream>
using namespace std;

const int SIZE = 7;

struct Node {
    int key;
    Node* next;
    Node(int k, Node* n) : key(k), next(n) {}
};

Node* table[SIZE];

int hashOf(int key) {
    return key % SIZE;
}

//@ op Park a car | key=24 | O(1) average | Go to its bucket, add in front
void insert(int key) {
    int b = hashOf(key);
    table[b] = new Node(key, table[b]);
}

//@ op Find a car | key=15 | O(1) average | Only one bucket is checked
bool search(int key) {
    int b = hashOf(key);
    Node* cur = table[b];
    while (cur != nullptr) {
        if (cur->key == key) {
            return true;
        }
        cur = cur->next;
    }
    return false;
}

//@ op Car leaves | key=15 | O(1) average | A linked list delete inside one bucket
void remove(int key) {
    int b = hashOf(key);
    Node* prev = nullptr;
    Node* cur = table[b];
    while (cur != nullptr && cur->key != key) {
        prev = cur;
        cur = cur->next;
    }
    if (cur == nullptr) {
        cout << "Car " << key << " is not here." << endl;
        return;
    }
    if (prev == nullptr) {
        table[b] = cur->next;
    } else {
        prev->next = cur->next;
    }
    delete cur;
}

//@ setup
void setup() {
    insert(8);
    insert(15);
    insert(22);
    insert(3);
    insert(12);
    insert(6);
    insert(31);
}

int main() {
    setup();
    insert(24);
    cout << search(15);
    remove(15);
    cout << search(15) << search(22);
    return 0;
}
