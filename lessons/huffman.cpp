//@ name Huffman coding
//@ family trees
//@ about Letters that come often get short codes, rare letters get long ones. The tree decides: keep joining the two lightest piles until one is left.
//@ used ZIP files, JPEG pictures, MP3 music
#include <iostream>
using namespace std;

struct Node {
    int count;
    char letter;
    Node* left;
    Node* right;
    Node(int c, char l, Node* a, Node* b) : count(c), letter(l), left(a), right(b) {}
};

Node* pile[12];
int piles = 0;

//@ quiet Throw away the old tree.
void erase(Node* node) {
    if (node == nullptr) {
        return;
    }
    erase(node->left);
    erase(node->right);
    delete node;
}

//@ quiet Count how often each letter comes. Every letter starts as its own little tree.
void countLetters(string word) {
    for (int i = 0; i < word.length(); i++) {
        int p = 0;
        while (p < piles && pile[p]->letter != word[i]) {
            p++;
        }
        if (p == piles) {
            pile[piles] = new Node(0, word[i], nullptr, nullptr);
            piles++;
        }
        pile[p]->count++;
    }
}

// takes the lightest pile out of the array
Node* takeLightest() {
    int best = 0;
    for (int i = 1; i < piles; i++) {
        if (pile[i]->count < pile[best]->count) {
            best = i;
        }
    }
    Node* light = pile[best];
    piles--;
    pile[best] = pile[piles];
    pile[piles] = nullptr;
    return light;
}

//@ op Build the tree | word="banana" | O(n log n) with a heap | Join the two lightest, again and again
void build(string word) {
    for (int i = 0; i < piles; i++) {
        erase(pile[i]);
        pile[i] = nullptr;
    }
    piles = 0;
    countLetters(word);
    while (piles > 1) {
        Node* a = takeLightest();
        Node* b = takeLightest();
        pile[piles] = new Node(a->count + b->count, ' ', a, b);
        piles++;
    }
}

void walk(Node* node, string code) {
    if (node->left == nullptr) {
        cout << node->letter << " = " << code << endl;
        return;
    }
    walk(node->left, code + "0");
    walk(node->right, code + "1");
}

//@ op Read the codes | | O(letters) | Left is 0, right is 1
void showCodes() {
    if (piles == 1) {
        walk(pile[0], "");
    }
}

//@ setup
void setup() {
    build("cafecaca");
}

int main() {
    setup();
    showCodes();
    build("banana");
    showCodes();
    return 0;
}
