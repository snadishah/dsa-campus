// queue.h - a circular queue. front and rear walk around the array, so slots
// freed at the front are used again. If it fills up, we copy into a bigger one.
#pragma once
#include "vec.h"

template <class T>
class Queue {
    Vec<T> slots;
    int front_ = 0;
    int count = 0;

public:
    Queue() { slots.resize(8); }
    int size() const { return count; }
    int capacity() const { return slots.size(); }
    int frontIndex() const { return front_; }
    bool empty() const { return count == 0; }
    const T& at(int i) const { return slots[(front_ + i) % slots.size()]; }   // i-th from the front
    const T& slot(int i) const { return slots[i]; }
    T& front() { return slots[front_]; }

    void enqueue(const T& x) {
        if (count == slots.size()) {
            Vec<T> bigger;
            for (int i = 0; i < count; i++) bigger.push(at(i));
            bigger.resize(count * 2);
            slots = std::move(bigger);
            front_ = 0;
        }
        slots[(front_ + count) % slots.size()] = x;
        count++;
    }
    T dequeue() {
        T x = std::move(slots[front_]);
        front_ = (front_ + 1) % slots.size();
        count--;
        return x;
    }
    void clear() { front_ = count = 0; }
};
