//@ name AVL tree
//@ family trees
//@ about A search tree that refuses to lean. If one side of any node gets two levels taller, a rotation lifts it back, so a search is always O(log n).
//@ used In-memory databases, and the heap inside this app's memory view
//@ show height
#include <iostream>
using namespace std;

struct Node {
    int key;
    int height;
    Node* left;
    Node* right;
    Node(int k) : key(k), height(1), left(nullptr), right(nullptr) {}
};

Node* root = nullptr;

int height(Node* node) {
    return node == nullptr ? 0 : node->height;
}

int balance(Node* node) {
    return height(node->left) - height(node->right);
}

void update(Node* node) {
    node->height = max(height(node->left), height(node->right)) + 1;
}

Node* rotateRight(Node* z) {
    Node* y = z->left;
    z->left = y->right;
    y->right = z;
    update(z);
    update(y);
    return y;
}

Node* rotateLeft(Node* z) {
    Node* y = z->right;
    z->right = y->left;
    y->left = z;
    update(z);
    update(y);
    return y;
}

Node* fix(Node* node) {
    update(node);
    int b = balance(node);
    if (b > 1) {
        if (balance(node->left) < 0) {
            node->left = rotateLeft(node->left);
        }
        return rotateRight(node);
    }
    if (b < -1) {
        if (balance(node->right) > 0) {
            node->right = rotateRight(node->right);
        }
        return rotateLeft(node);
    }
    return node;
}

Node* insertNode(Node* node, int key) {
    if (node == nullptr) {
        return new Node(key);
    }
    if (key < node->key) {
        node->left = insertNode(node->left, key);
    } else if (key > node->key) {
        node->right = insertNode(node->right, key);
    } else {
        return node;
    }
    return fix(node);
}

//@ op Add a book | key=42 | O(log n) | Insert, then check the balance on the way up
void insert(int key) {
    root = insertNode(root, key);
}

Node* deleteNode(Node* node, int key) {
    if (node == nullptr) {
        return nullptr;
    }
    if (key < node->key) {
        node->left = deleteNode(node->left, key);
    } else if (key > node->key) {
        node->right = deleteNode(node->right, key);
    } else if (node->left == nullptr || node->right == nullptr) {
        Node* child = node->left != nullptr ? node->left : node->right;
        delete node;
        return child;
    } else {
        Node* next = node->right;
        while (next->left != nullptr) {
            next = next->left;
        }
        node->key = next->key;
        node->right = deleteNode(node->right, next->key);
    }
    return fix(node);
}

//@ op Remove a book | key=10 | O(log n) | May need a rotation at every level
void remove(int key) {
    root = deleteNode(root, key);
}

//@ op Find a book | key=45 | O(log n) | Same as any search tree
bool search(int key) {
    Node* cur = root;
    while (cur != nullptr && cur->key != key) {
        cur = key < cur->key ? cur->left : cur->right;
    }
    return cur != nullptr;
}

//@ setup
void setup() {
    int keys[6] = {40, 20, 50, 10, 30, 45};
    for (int i = 0; i < 6; i++) {
        insert(keys[i]);
    }
}

void show(Node* node) {
    if (node == nullptr) return;
    cout << node->key << ":" << node->height << " ";
    show(node->left);
    show(node->right);
}

int main() {
    setup();
    insert(25);
    remove(10);
    show(root);
    for (int i = 60; i < 70; i++) insert(i);
    cout << "| " << root->height << search(45);
    return 0;
}
