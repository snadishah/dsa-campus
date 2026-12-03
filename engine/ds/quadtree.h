// quadtree.h - finds what is under the mouse without checking everything.
//
// The screen is a square region. When a region holds too many rectangles it
// splits into four quarters, and each rectangle drops into the quarter that
// fully contains it. A lookup walks down one path: about log n instead of n.
#pragma once
#include "vec.h"

struct Rect {
    double x = 0, y = 0, w = 0, h = 0;
    bool has(double px, double py) const { return px >= x && py >= y && px < x + w && py < y + h; }
    double cx() const { return x + w / 2; }
    double cy() const { return y + h / 2; }
    double right() const { return x + w; }
    double bottom() const { return y + h; }
    Rect inset(double d) const { return Rect{x + d, y + d, w - 2 * d, h - 2 * d}; }
};

class QuadTree {
public:
    struct Item { Rect box; int id; };
    struct Node {
        Rect area;
        int depth = 0;
        Vec<Item> items;
        Node* quarter[4] = {nullptr, nullptr, nullptr, nullptr};
    };

private:
    static const int LIMIT = 4, DEEPEST = 7;
    Node* root_ = nullptr;
    int nodes = 0, total = 0;

    static void destroy(Node* n) { if (!n) return; for (int i = 0; i < 4; i++) destroy(n->quarter[i]); delete n; }
    static Rect quarterArea(const Rect& a, int i) {
        return Rect{a.x + (i % 2) * a.w / 2, a.y + (i / 2) * a.h / 2, a.w / 2, a.h / 2};
    }
    static int fits(const Node* n, const Rect& b) {
        for (int i = 0; i < 4; i++) {
            Rect q = quarterArea(n->area, i);
            if (b.x >= q.x && b.y >= q.y && b.right() <= q.right() && b.bottom() <= q.bottom()) return i;
        }
        return -1;
    }
    void split(Node* n) {
        for (int i = 0; i < 4; i++) {
            n->quarter[i] = new Node();
            n->quarter[i]->area = quarterArea(n->area, i);
            n->quarter[i]->depth = n->depth + 1;
            nodes++;
        }
        Vec<Item> stay;
        for (int i = 0; i < n->items.size(); i++) {
            int q = fits(n, n->items[i].box);
            if (q < 0) stay.push(n->items[i]); else insert(n->quarter[q], n->items[i]);
        }
        n->items = std::move(stay);
    }
    void insert(Node* n, const Item& it) {
        if (n->quarter[0]) {
            int q = fits(n, it.box);
            if (q >= 0) { insert(n->quarter[q], it); return; }
        }
        n->items.push(it);
        if (!n->quarter[0] && n->items.size() > LIMIT && n->depth < DEEPEST) split(n);
    }

public:
    mutable long queries = 0, checked = 0, wouldCheck = 0;

    QuadTree() {}
    QuadTree(const QuadTree&) = delete;
    QuadTree& operator=(const QuadTree&) = delete;
    ~QuadTree() { destroy(root_); }

    void reset(const Rect& area) { destroy(root_); root_ = new Node(); root_->area = area; nodes = 1; total = 0; }
    void insert(const Rect& box, int id) { insert(root_, Item{box, id}); total++; }
    const Node* root() const { return root_; }
    int nodeCount() const { return nodes; }
    int size() const { return total; }
    void swap(QuadTree& o) { std::swap(root_, o.root_); std::swap(nodes, o.nodes); std::swap(total, o.total); }

    // Ids of every rectangle containing the point. `path` gets the regions visited.
    void at(double x, double y, Vec<int>& out, Vec<const Node*>* path = nullptr) const {
        queries++;
        wouldCheck += total;
        for (Node* n = root_; n;) {
            if (path) path->push(n);
            for (int i = 0; i < n->items.size(); i++) { checked++; if (n->items[i].box.has(x, y)) out.push(n->items[i].id); }
            if (!n->quarter[0]) return;
            int q = (x >= n->area.cx()) + 2 * (y >= n->area.cy());
            n = n->quarter[q];
        }
    }
};
