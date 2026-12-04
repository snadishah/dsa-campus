// Small programs to start from in "Write C++".
const NODE = `#include <iostream>
using namespace std;

struct Node {
    int data;
    Node* next;
    Node(int d) : data(d), next(nullptr) {}
};
`;
export const STARTERS = [
  {
    name: 'Swap with pointers',
    about: 'Two variables and their addresses',
    code: `#include <iostream>
using namespace std;

void swapValues(int* a, int* b) {
    int keep = *a;
    *a = *b;
    *b = keep;
}

int main() {
    int x = 5;
    int y = 9;
    swapValues(&x, &y);
    cout << x << " " << y << endl;
    return 0;
}
`,
  },
  {
    name: 'A linked list',
    about: 'Build one and walk along it',
    code: `${NODE}
int main() {
    Node* head = nullptr;
    for (int i = 5; i >= 1; i--) {
        Node* n = new Node(i * 10);
        n->next = head;
        head = n;
    }
    for (Node* p = head; p != nullptr; p = p->next) {
        cout << p->data << " ";
    }
    return 0;
}
`,
  },
  {
    name: 'A memory leak',
    about: 'A sign that nobody can find again',
    code: `${NODE}
int main() {
    Node* head = new Node(1);
    head->next = new Node(2);
    // head moves on, and nothing points at the first sign any more
    head = head->next;
    return 0;
}
`,
  },
  {
    name: 'A dangling pointer',
    about: 'Using memory after delete',
    code: `${NODE}
int main() {
    Node* a = new Node(7);
    Node* b = a;
    delete a;
    cout << b->data << endl;
    return 0;
}
`,
  },
  {
    name: 'A small tree',
    about: 'Insert numbers and print them in order',
    code: `#include <iostream>
using namespace std;

struct Node {
    int key;
    Node* left;
    Node* right;
    Node(int k) : key(k), left(nullptr), right(nullptr) {}
};

Node* insert(Node* root, int key) {
    if (root == nullptr) {
        return new Node(key);
    }
    if (key < root->key) {
        root->left = insert(root->left, key);
    } else {
        root->right = insert(root->right, key);
    }
    return root;
}

void print(Node* root) {
    if (root == nullptr) {
        return;
    }
    print(root->left);
    cout << root->key << " ";
    print(root->right);
}

int main() {
    Node* root = nullptr;
    int numbers[6] = {50, 30, 70, 20, 40, 60};
    for (int i = 0; i < 6; i++) {
        root = insert(root, numbers[i]);
    }
    print(root);
    return 0;
}
`,
  },
];
