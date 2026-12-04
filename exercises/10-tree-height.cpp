//@ name The height of a tree
//@ topic bst
//@ level 1
//@ about Write `height`. An empty tree has height 0, and a tree with only a root has height 1.
//@ hint Ask both children for their height, take the bigger one and add 1. The base case is null.
//@ watch root
//@ make insert(?) 0-7
//@ numbers different
//@ try heightOfTree()
#include <iostream>
using namespace std;

struct Node {
    int data;
    Node* left;
    Node* right;
    Node(int d) : data(d), left(nullptr), right(nullptr) {}
};
Node* root = nullptr;

Node* insertNode(Node* node, int value) {
    if (node == nullptr) {
        return new Node(value);
    }
    if (value < node->data) {
        node->left = insertNode(node->left, value);
    } else if (value > node->data) {
        node->right = insertNode(node->right, value);
    }
    return node;
}
//@ op Add a value | value=40
void insert(int value) {
    root = insertNode(root, value);
}

//@ write height
int height(Node* node) {
    if (node == nullptr) {
        return 0;
    }
    return 1 + max(height(node->left), height(node->right));
}

//@ op heightOfTree |
int heightOfTree() {
    return height(root);
}

int main() {
    return 0;
}
