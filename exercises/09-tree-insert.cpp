//@ name Insert into a search tree
//@ topic bst
//@ level 2
//@ about Write `insert`. Smaller values go to the left, bigger values to the right. If the value is already there, nothing happens.
//@ hint Walk down with a pointer and look at the child **before** you step. If it is null, the new node goes there.
//@ watch root
//@ make insert(?) 0-7
//@ numbers different
//@ try insert(?)
#include <iostream>
using namespace std;

struct Node {
    int data;
    Node* left;
    Node* right;
    Node(int d) : data(d), left(nullptr), right(nullptr) {}
};
Node* root = nullptr;

//@ write insert
//@ op insert | value=40
void insert(int value) {
    if (root == nullptr) {
        root = new Node(value);
        return;
    }
    Node* cur = root;
    while (true) {
        if (value == cur->data) {
            return;
        }
        if (value < cur->data) {
            if (cur->left == nullptr) {
                cur->left = new Node(value);
                return;
            }
            cur = cur->left;
        } else {
            if (cur->right == nullptr) {
                cur->right = new Node(value);
                return;
            }
            cur = cur->right;
        }
    }
}

int main() {
    return 0;
}
