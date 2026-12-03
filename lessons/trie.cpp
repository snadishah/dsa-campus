//@ name Trie
//@ family trees
//@ about One letter per step. Words that start the same way share the same path, so finding every word with a prefix costs only the length of the prefix.
//@ used The search box on this app's front page, phone keyboards, spell checkers
#include <iostream>
using namespace std;

struct Node {
    char letter;
    bool word;
    Node* child[26];
    Node(char c) : letter(c), word(false) {
        for (int i = 0; i < 26; i++) {
            child[i] = nullptr;
        }
    }
};

Node* root = new Node('*');

//@ op Add a word | word="care" | O(length) | Follow the letters, make the missing ones
void insert(string word) {
    Node* cur = root;
    for (int i = 0; i < word.length(); i++) {
        int k = word[i] - 'a';
        if (cur->child[k] == nullptr) {
            cur->child[k] = new Node(word[i]);
        }
        cur = cur->child[k];
    }
    cur->word = true;
}

//@ op Find a word | word="cat" | O(length) | The last letter must be marked as a word
bool search(string word) {
    Node* cur = root;
    for (int i = 0; i < word.length(); i++) {
        int k = word[i] - 'a';
        if (cur->child[k] == nullptr) {
            return false;
        }
        cur = cur->child[k];
    }
    return cur->word;
}

//@ op Words that start with | prefix="do" | O(length) | Any path at all is enough
bool startsWith(string prefix) {
    Node* cur = root;
    for (int i = 0; i < prefix.length(); i++) {
        int k = prefix[i] - 'a';
        if (cur->child[k] == nullptr) {
            return false;
        }
        cur = cur->child[k];
    }
    return true;
}

//@ setup
void setup() {
    insert("cat");
    insert("car");
    insert("can");
    insert("dog");
    insert("dot");
    insert("do");
}

int main() {
    setup();
    insert("care");
    cout << search("cat") << search("ca") << startsWith("do") << search("care");
    return 0;
}
