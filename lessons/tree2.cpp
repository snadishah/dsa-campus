//@ name Tree problems
//@ family trees
//@ about Classic questions about a binary tree. Almost every answer is a short recursive function: solve it for the left side, for the right side, and put the two together.
//@ used File systems, family trees, checking that a search tree is still correct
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

void postOrderFrom(Node* node) {
    if (node == nullptr) {
        return;
    }
    postOrderFrom(node->left);
    postOrderFrom(node->right);
    cout << node->key << " ";
}

//@ op Post-order walk | | O(n) | Left, right, then me. Used to delete a whole tree
void postOrder() {
    postOrderFrom(root);
    cout << endl;
}

int leavesFrom(Node* node) {
    if (node == nullptr) {
        return 0;
    }
    if (node->left == nullptr && node->right == nullptr) {
        return 1;
    }
    return leavesFrom(node->left) + leavesFrom(node->right);
}

//@ op Count the leaves | | O(n) | A leaf has no children; ask both sides and add
int countLeaves() {
    int leaves = leavesFrom(root);
    cout << leaves << " leaves" << endl;
    return leaves;
}

void mirrorFrom(Node* node) {
    if (node == nullptr) {
        return;
    }
    Node* temp = node->left;
    node->left = node->right;
    node->right = temp;
    mirrorFrom(node->left);
    mirrorFrom(node->right);
}

//@ op Mirror | | O(n) | Swap the two children of every node
void mirror() {
    mirrorFrom(root);
}

//@ op Smallest and largest | | O(height) | Always left for the smallest, always right for the largest
void smallest() {
    if (root == nullptr) {
        cout << "The tree is empty" << endl;
        return;
    }
    Node* low = root;
    while (low->left != nullptr) {
        low = low->left;
    }
    Node* high = root;
    while (high->right != nullptr) {
        high = high->right;
    }
    cout << "Smallest " << low->key << ", largest " << high->key << endl;
}

//@ op Lowest common ancestor | a=10 b=40 | O(height) | Go down while both keys are on the same side
int lca(int a, int b) {
    Node* node = root;
    while (node != nullptr) {
        if (a < node->key && b < node->key) {
            node = node->left;
        } else if (a > node->key && b > node->key) {
            node = node->right;
        } else {
            cout << node->key << endl;
            return node->key;
        }
    }
    cout << "The tree is empty" << endl;
    return -1;
}

bool checkFrom(Node* node, int low, int high) {
    if (node == nullptr) {
        return true;
    }
    if (node->key <= low || node->key >= high) {
        return false;
    }
    return checkFrom(node->left, low, node->key) && checkFrom(node->right, node->key, high);
}

//@ op Is it a search tree? | | O(n) | Every key must lie between the limits set by the nodes above it
bool isBst() {
    bool ok = checkFrom(root, -1000000, 1000000);
    if (ok) {
        cout << "Yes, it is a search tree" << endl;
    } else {
        cout << "No, it is not a search tree" << endl;
    }
    return ok;
}

//@ op Add a key | key=35 | O(height) | Walk down until there is an empty spot
void insert(int key) {
    root = insertNode(root, key);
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
    postOrder();
    countLeaves();
    smallest();
    lca(10, 40);
    lca(65, 80);
    isBst();
    mirror();
    isBst();
    return 0;
}
