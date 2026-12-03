// hashmap.h - hash table with separate chaining.
//
// A key is hashed to a bucket number; each bucket is a singly linked list.
// When items > buckets we double the buckets and rehash, so chains stay short
// and find / insert / remove are O(1) on average.
#pragma once
#include "str.h"

inline unsigned hashOf(int k) {
    unsigned x = (unsigned)k;                       // mix the bits so 1,2,3 do not clump
    x ^= x >> 16; x *= 0x45d9f3bu; x ^= x >> 16; x *= 0x45d9f3bu; x ^= x >> 16;
    return x;
}
inline unsigned hashOf(const Str& k) {
    unsigned h = 2166136261u;                       // FNV-1a: one multiply per letter
    for (int i = 0; i < k.size(); i++) { h ^= (unsigned char)k[i]; h *= 16777619u; }
    return h;
}

template <class K, class V>
class HashMap {
public:
    struct Node { K key; V value; Node* next; };

private:
    Vec<Node*> buckets;
    int count = 0;

    void rehash(int n) {
        Vec<Node*> old = std::move(buckets);
        buckets = Vec<Node*>();
        for (int i = 0; i < n; i++) buckets.push(nullptr);
        for (int i = 0; i < old.size(); i++)
            for (Node* p = old[i]; p;) {
                Node* next = p->next;
                int b = hashOf(p->key) % n;
                p->next = buckets[b];
                buckets[b] = p;
                p = next;
            }
    }

public:
    mutable long lookups = 0, hops = 0;             // how hard it has worked (shown in X-ray)

    HashMap() { rehash(8); }
    ~HashMap() { clear(); }
    HashMap(const HashMap&) = delete;
    HashMap& operator=(const HashMap&) = delete;

    int size() const { return count; }
    int bucketCount() const { return buckets.size(); }
    const Node* bucket(int i) const { return buckets[i]; }

    V* find(const K& key) const {
        lookups++;
        for (Node* p = buckets[hashOf(key) % buckets.size()]; p; p = p->next) {
            hops++;
            if (p->key == key) return &p->value;
        }
        return nullptr;
    }
    bool has(const K& key) const { return find(key) != nullptr; }

    V& operator[](const K& key) {
        if (V* v = find(key)) return *v;
        if (count >= buckets.size()) rehash(buckets.size() * 2);
        int b = hashOf(key) % buckets.size();
        buckets[b] = new Node{key, V(), buckets[b]};
        count++;
        return buckets[b]->value;
    }

    bool remove(const K& key) {
        Node** link = &buckets[hashOf(key) % buckets.size()];
        while (*link) {
            if ((*link)->key == key) {
                Node* dead = *link;
                *link = dead->next;
                delete dead;
                count--;
                return true;
            }
            link = &(*link)->next;
        }
        return false;
    }

    void clear() {
        for (int i = 0; i < buckets.size(); i++) {
            for (Node* p = buckets[i]; p;) { Node* n = p->next; delete p; p = n; }
            buckets[i] = nullptr;
        }
        count = 0;
    }
};
