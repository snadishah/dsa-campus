// vec.h - a dynamic array (our own std::vector).
//
// Idea: keep a block bigger than we need. When it fills up, get a block twice
// as big and move everything across. Doubling makes push O(1) on average:
// n pushes copy at most 1 + 2 + 4 + ... + n < 2n items in total.
#pragma once
#include <cstdlib>
#include <new>
#include <utility>

template <class T>
class Vec {
    T* items = nullptr;
    int count = 0;
    int room = 0;      // how many items fit before we must grow

public:
    Vec() {}
    Vec(const Vec& o) { reserve(o.count); for (int i = 0; i < o.count; i++) push(o.items[i]); }
    Vec(Vec&& o) noexcept : items(o.items), count(o.count), room(o.room) { o.items = nullptr; o.count = o.room = 0; }
    ~Vec() { clear(); free(items); }

    Vec& operator=(const Vec& o) {
        if (this == &o) return *this;
        clear();
        reserve(o.count);
        for (int i = 0; i < o.count; i++) push(o.items[i]);
        return *this;
    }
    Vec& operator=(Vec&& o) noexcept {
        if (this == &o) return *this;
        clear(); free(items);
        items = o.items; count = o.count; room = o.room;
        o.items = nullptr; o.count = o.room = 0;
        return *this;
    }

    int size() const { return count; }
    int capacity() const { return room; }
    bool empty() const { return count == 0; }
    T& operator[](int i) { return items[i]; }
    const T& operator[](int i) const { return items[i]; }
    T& back() { return items[count - 1]; }
    const T& back() const { return items[count - 1]; }
    T* begin() { return items; }
    T* end() { return items + count; }
    const T* begin() const { return items; }
    const T* end() const { return items + count; }
    T* data() { return items; }

    void reserve(int n) {
        if (n <= room) return;
        int bigger = room ? room : 4;
        while (bigger < n) bigger *= 2;
        T* fresh = (T*)malloc(sizeof(T) * bigger);
        for (int i = 0; i < count; i++) {
            new (&fresh[i]) T(std::move(items[i]));
            items[i].~T();
        }
        free(items);
        items = fresh;
        room = bigger;
    }

    T& push(const T& x) { T copy(x); reserve(count + 1); new (&items[count]) T(std::move(copy)); return items[count++]; }
    T& push(T&& x) { T moved(std::move(x)); reserve(count + 1); new (&items[count]) T(std::move(moved)); return items[count++]; }

    T pop() {
        T last = std::move(items[count - 1]);
        items[--count].~T();
        return last;
    }

    // O(n): everything after position i shifts one place.
    void insertAt(int i, const T& x) {
        push(x);
        for (int k = count - 1; k > i; k--) std::swap(items[k], items[k - 1]);
    }
    void removeAt(int i) {
        for (int k = i; k + 1 < count; k++) items[k] = std::move(items[k + 1]);
        pop();
    }

    void resize(int n) {
        while (count > n) pop();
        reserve(n);
        while (count < n) { new (&items[count]) T(); count++; }
    }
    void clear() { while (count > 0) items[--count].~T(); }

    int indexOf(const T& x) const {
        for (int i = 0; i < count; i++) if (items[i] == x) return i;
        return -1;
    }
};
