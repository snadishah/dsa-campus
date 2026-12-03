// list.h - a circular doubly linked list, and an LRU cache built from
// that list plus a hash map.
#pragma once
#include "hashmap.h"

template <class T>
class RingList {
public:
    struct Node { T data; Node* prev; Node* next; };

private:
    Node* head_ = nullptr;
    int count = 0;

public:
    RingList() {}
    RingList(const RingList&) = delete;
    RingList& operator=(const RingList&) = delete;
    ~RingList() { clear(); }

    int size() const { return count; }
    Node* head() const { return head_; }

    // Adds just before the head, which in a circle means "at the end".
    Node* add(const T& x) {
        Node* n = new Node{x, nullptr, nullptr};
        if (!head_) { n->prev = n->next = n; head_ = n; }
        else {
            n->next = head_;
            n->prev = head_->prev;
            head_->prev->next = n;
            head_->prev = n;
        }
        count++;
        return n;
    }
    Node* addFront(const T& x) { head_ = add(x); return head_; }
    void unlink(Node* n) {
        if (n->next == n) head_ = nullptr;
        else {
            n->prev->next = n->next;
            n->next->prev = n->prev;
            if (head_ == n) head_ = n->next;
        }
        delete n;
        count--;
    }
    void moveToFront(Node* n) {
        if (n == head_) return;
        n->prev->next = n->next;
        n->next->prev = n->prev;
        n->next = head_;
        n->prev = head_->prev;
        head_->prev->next = n;
        head_->prev = n;
        head_ = n;
    }
    void clear() { while (head_) unlink(head_); }
};

// Remembers the last `cap` answers. The hash map finds an entry in O(1), the
// list knows which entry was used longest ago, so evicting is O(1) too.
template <class K, class V>
class LruCache {
public:
    struct Entry { K key; V value; };
    typedef typename RingList<Entry>::Node Link;

private:
    RingList<Entry> order;              // head = used most recently
    HashMap<K, Link*> index;
    int cap;

public:
    long hits = 0, misses = 0, evictions = 0;

    explicit LruCache(int capacity) : cap(capacity) {}
    int size() const { return order.size(); }
    int capacity() const { return cap; }
    const RingList<Entry>& list() const { return order; }

    V* get(const K& k) {
        Link** found = index.find(k);
        if (!found) { misses++; return nullptr; }
        hits++;
        order.moveToFront(*found);
        return &(*found)->data.value;
    }
    void put(const K& k, const V& v) {
        if (order.size() >= cap) {
            Link* oldest = order.head()->prev;
            index.remove(oldest->data.key);
            order.unlink(oldest);
            evictions++;
        }
        index[k] = order.addFront(Entry{k, v});
    }
    void clear() { order.clear(); index.clear(); }
};
