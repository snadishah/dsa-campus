// trie.h - a prefix tree. Each edge is one letter, so finding every word that
// starts with a prefix costs only the length of the prefix.
#pragma once
#include "str.h"

class Trie {
public:
    struct Node {
        char letter = 0;
        Node* child = nullptr;          // first child
        Node* sibling = nullptr;        // next child of the same parent, in letter order
        Vec<int> ids;                   // items whose word ends here
        int below = 0;                  // how many words pass through
    };

private:
    Node root_;
    int nodes = 1;
    int words = 0;

    static Node* step(const Node* n, char c) {
        for (Node* p = n->child; p; p = p->sibling) if (p->letter == c) return p;
        return nullptr;
    }
    static void destroy(Node* n) { while (n) { Node* s = n->sibling; destroy(n->child); delete n; n = s; } }
    static void gather(const Node* n, Vec<int>& out) {
        for (int i = 0; i < n->ids.size(); i++) if (out.indexOf(n->ids[i]) < 0) out.push(n->ids[i]);
        for (Node* p = n->child; p; p = p->sibling) gather(p, out);
    }

public:
    mutable long steps = 0;

    Trie() {}
    Trie(const Trie&) = delete;
    Trie& operator=(const Trie&) = delete;
    ~Trie() { destroy(root_.child); }

    const Node* root() const { return &root_; }
    int nodeCount() const { return nodes; }
    int wordCount() const { return words; }

    void insert(const Str& word, int id) {
        Node* n = &root_;
        for (int i = 0; i < word.size(); i++) {
            Node* next = step(n, word[i]);
            if (!next) {
                next = new Node();
                next->letter = word[i];
                Node** link = &n->child;
                while (*link && (*link)->letter < word[i]) link = &(*link)->sibling;
                next->sibling = *link;
                *link = next;
                nodes++;
            }
            next->below++;
            n = next;
        }
        n->ids.push(id);
        words++;
    }
    const Node* walk(const Str& prefix) const {
        const Node* n = &root_;
        for (int i = 0; i < prefix.size() && n; i++) { steps++; n = step(n, prefix[i]); }
        return n;
    }
    Vec<int> withPrefix(const Str& prefix) const {
        Vec<int> out;
        if (const Node* n = walk(prefix)) gather(n, out);
        return out;
    }
};

// Edit distance (Levenshtein): the fewest insertions, deletions and
// replacements that turn a into b. Dynamic programming, O(|a| * |b|).
// `table` is left filled in so that it can be shown.
inline int editDistance(const Str& a, const Str& b, Vec<int>& table) {
    int n = a.size(), m = b.size();
    table.resize((n + 1) * (m + 1));
    for (int i = 0; i <= n; i++)
        for (int j = 0; j <= m; j++) {
            int best;
            if (i == 0) best = j;
            else if (j == 0) best = i;
            else {
                best = table[(i - 1) * (m + 1) + j - 1] + (a[i - 1] != b[j - 1]);
                int del = table[(i - 1) * (m + 1) + j] + 1, ins = table[i * (m + 1) + j - 1] + 1;
                if (del < best) best = del;
                if (ins < best) best = ins;
            }
            table[i * (m + 1) + j] = best;
        }
    return table[n * (m + 1) + m];
}
