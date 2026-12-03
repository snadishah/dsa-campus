// avl.h - an ordered map that keeps itself balanced.
//
// Same conventions as the CS-250 notes: height counts nodes (empty = 0) and
// balance = height(left) - height(right). Whenever balance leaves -1..+1 we
// rotate, so the height stays about log n and every operation is O(log n).
// Each node also stores the size of its subtree, so we can ask for the k-th
// smallest key or the rank of a key in O(log n).
#pragma once
#include "vec.h"

template <class K, class V>
class AvlMap {
public:
    struct Node {
        K key;
        V value;
        Node* left = nullptr;
        Node* right = nullptr;
        int height = 1;
        int size = 1;
    };

private:
    Node* root_ = nullptr;

    static int h(Node* n) { return n ? n->height : 0; }
    static int sz(Node* n) { return n ? n->size : 0; }
    static void update(Node* n) {
        int l = h(n->left), r = h(n->right);
        n->height = (l > r ? l : r) + 1;
        n->size = sz(n->left) + sz(n->right) + 1;
    }
    Node* rotateRight(Node* z) {
        Node* y = z->left;
        z->left = y->right;
        y->right = z;
        update(z); update(y);
        rotations++;
        return y;
    }
    Node* rotateLeft(Node* z) {
        Node* y = z->right;
        z->right = y->left;
        y->left = z;
        update(z); update(y);
        rotations++;
        return y;
    }
    Node* rebalance(Node* n) {
        update(n);
        int b = h(n->left) - h(n->right);
        if (b > 1) {
            if (h(n->left->left) < h(n->left->right)) n->left = rotateLeft(n->left);      // LR
            return rotateRight(n);                                                        // LL
        }
        if (b < -1) {
            if (h(n->right->right) < h(n->right->left)) n->right = rotateRight(n->right); // RL
            return rotateLeft(n);                                                         // RR
        }
        return n;
    }
    Node* insert(Node* n, const K& k, const V& v) {
        if (!n) { Node* f = new Node(); f->key = k; f->value = v; return f; }
        if (k < n->key) n->left = insert(n->left, k, v);
        else if (n->key < k) n->right = insert(n->right, k, v);
        else { n->value = v; return n; }
        return rebalance(n);
    }
    Node* remove(Node* n, const K& k) {
        if (!n) return nullptr;
        if (k < n->key) n->left = remove(n->left, k);
        else if (n->key < k) n->right = remove(n->right, k);
        else if (!n->left || !n->right) {
            Node* child = n->left ? n->left : n->right;
            delete n;
            return child;
        } else {
            Node* s = n->right;                     // in-order successor
            while (s->left) s = s->left;
            n->key = s->key;
            n->value = s->value;
            n->right = remove(n->right, s->key);
        }
        return rebalance(n);
    }
    static void destroy(Node* n) { if (n) { destroy(n->left); destroy(n->right); delete n; } }
    static void collect(Node* n, Vec<Node*>& out) { if (n) { collect(n->left, out); out.push(n); collect(n->right, out); } }

public:
    mutable long visits = 0;
    long rotations = 0;

    AvlMap() {}
    AvlMap(const AvlMap&) = delete;
    AvlMap& operator=(const AvlMap&) = delete;
    ~AvlMap() { clear(); }

    int size() const { return sz(root_); }
    int height() const { return h(root_); }
    Node* root() const { return root_; }
    void put(const K& k, const V& v) { root_ = insert(root_, k, v); }
    void erase(const K& k) { root_ = remove(root_, k); }
    void clear() { destroy(root_); root_ = nullptr; }

    Node* find(const K& k) const {
        Node* n = root_;
        while (n) {
            visits++;
            if (k < n->key) n = n->left;
            else if (n->key < k) n = n->right;
            else return n;
        }
        return nullptr;
    }
    // The last key that is not greater than k ("which block holds this address?").
    Node* floor(const K& k) const {
        Node *n = root_, *best = nullptr;
        while (n) {
            visits++;
            if (k < n->key) n = n->left;
            else { best = n; n = n->right; }
        }
        return best;
    }
    // k = 0 gives the smallest key.
    Node* kth(int k) const {
        Node* n = root_;
        while (n) {
            int left = sz(n->left);
            if (k < left) n = n->left;
            else if (k == left) return n;
            else { k -= left + 1; n = n->right; }
        }
        return nullptr;
    }
    Vec<Node*> inOrder() const { Vec<Node*> v; collect(root_, v); return v; }
};
