//@ name Binary search tree
//@ family trees
//@ about Smaller keys go left, bigger keys go right. Every comparison skips a whole side of the tree, as long as the tree stays bushy.
//@ used Sorted maps, finding all prices between two numbers
#include <iostream>
using namespace std;

struct Node {
    int key;
    Node* left;
    Node* right;
    Node(int k) : key(k), left(nullptr), right(nullptr) {}
};

Node* root = nullptr;

Node* insertNode(Node* node, int key) {
    if (node == nullptr) {
        return new Node(key);
    }
    if (key < node->key) {
        node->left = insertNode(node->left, key);
    } else if (key > node->key) {
        node->right = insertNode(node->right, key);
    }
    return node;
}

//@ op Add a book | key=35 | O(height) | Walk down until there is an empty spot
void insert(int key) {
    root = insertNode(root, key);
}

//@ op Find a book | key=60 | O(height) | Left or right at every node
bool search(int key) {
    Node* cur = root;
    while (cur != nullptr) {
        if (key == cur->key) {
            return true;
        }
        if (key < cur->key) {
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    return false;
}

Node* smallest(Node* node) {
    while (node->left != nullptr) {
        node = node->left;
    }
    return node;
}

Node* deleteNode(Node* node, int key) {
    if (node == nullptr) {
        return nullptr;
    }
    if (key < node->key) {
        node->left = deleteNode(node->left, key);
    } else if (key > node->key) {
        node->right = deleteNode(node->right, key);
    } else if (node->left == nullptr) {
        Node* child = node->right;
        delete node;
        return child;
    } else if (node->right == nullptr) {
        Node* child = node->left;
        delete node;
        return child;
    } else {
        Node* next = smallest(node->right);
        node->key = next->key;
        node->right = deleteNode(node->right, next->key);
    }
    return node;
}

//@ op Remove a book | key=50 | O(height) | Two children? The next bigger key takes its place
void remove(int key) {
    root = deleteNode(root, key);
}

void visitInOrder(Node* node) {
    if (node == nullptr) {
        return;
    }
    visitInOrder(node->left);
    cout << node->key << " ";
    visitInOrder(node->right);
}

//@ op In-order walk | | O(n) | Left, me, right. The keys come out sorted
void inOrder() {
    visitInOrder(root);
}

void visitPreOrder(Node* node) {
    if (node == nullptr) {
        return;
    }
    cout << node->key << " ";
    visitPreOrder(node->left);
    visitPreOrder(node->right);
}

//@ op Pre-order walk | | O(n) | Me first, then left, then right
void preOrder() {
    visitPreOrder(root);
}

//@ op Level by level | | O(n) | A queue remembers who is next
void levelOrder() {
    Node* queue[32];
    int front = 0;
    int rear = 0;
    if (root != nullptr) {
        queue[rear++] = root;
    }
    while (front < rear) {
        Node* node = queue[front++];
        cout << node->key << " ";
        if (node->left != nullptr) queue[rear++] = node->left;
        if (node->right != nullptr) queue[rear++] = node->right;
    }
}

int heightOf(Node* node) {
    if (node == nullptr) {
        return 0;
    }
    int l = heightOf(node->left);
    int r = heightOf(node->right);
    return max(l, r) + 1;
}

//@ op Height | | O(n) | One more than the taller side
int height() {
    return heightOf(root);
}

//@ setup
void setup() {
    int keys[9] = {50, 30, 70, 20, 40, 60, 80, 10, 65};
    for (int i = 0; i < 9; i++) {
        insert(keys[i]);
    }
}

int main() {
    setup();
    insert(35);
    remove(50);
    inOrder();
    cout << "| ";
    levelOrder();
    cout << "| " << height() << search(60);
    return 0;
}
