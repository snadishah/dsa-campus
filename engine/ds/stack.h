// stack.h - a stack made of linked nodes. Push and pop touch only the top: O(1).
#pragma once

template <class T>
class Stack {
public:
    struct Node { T data; Node* below; };

private:
    Node* top_ = nullptr;
    int count = 0;

public:
    Stack() {}
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;
    ~Stack() { clear(); }

    int size() const { return count; }
    bool empty() const { return top_ == nullptr; }
    void push(const T& x) { top_ = new Node{x, top_}; count++; }
    T& top() { return top_->data; }
    const Node* topNode() const { return top_; }
    T pop() {
        Node* n = top_;
        T x = std::move(n->data);
        top_ = n->below;
        delete n;
        count--;
        return x;
    }
    void clear() { while (top_) pop(); }
};
