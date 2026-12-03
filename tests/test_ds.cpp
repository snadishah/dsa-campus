#include "../engine/ds/avl.h"
#include "../engine/ds/gapbuffer.h"
#include "../engine/ds/graph.h"
#include "../engine/ds/huffman.h"
#include "../engine/ds/list.h"
#include "../engine/ds/quadtree.h"
#include "../engine/ds/stack.h"
#include "../engine/ds/trie.h"
#include "test.h"

static unsigned seed = 7;
static int rnd(int n) { seed = seed * 1103515245u + 12345u; return (int)((seed >> 16) % n); }

static int checkAvl(const AvlMap<int, int>::Node* n, int lo, int hi) {
    if (!n) return 0;
    CHECK(n->key > lo && n->key < hi);
    int l = checkAvl(n->left, lo, n->key), r = checkAvl(n->right, n->key, hi);
    CHECK(l - r <= 1 && r - l <= 1);
    CHECK(n->height == (l > r ? l : r) + 1);
    return n->height;
}

void testStructures() {
    printf("structures\n");
    {   // Vec
        Vec<Str> v;
        for (int i = 0; i < 1000; i++) v.push(text("item ", i));
        v.removeAt(0); v.insertAt(5, "new");
        CHECK(v.size() == 1000 && v[0] == "item 1" && v[5] == "new" && v[6] == "item 6" && v.back() == "item 999");
        Vec<Str> w = v;
        w[0] = "changed";
        CHECK(v[0] == "item 1");
        v.push(v[0]);
        CHECK(v.back() == "item 1");
    }
    {   // Str and KMP
        Str s = "aabaabaaab";
        CHECK(s.find("aaab") == 6 && s.find("abc") == -1 && s.find("aab", 1) == 3);
        CHECK(commas(1234567) == "1,234,567" && commas(-12) == "-12" && commas(100) == "100");
    }
    {   // HashMap against a plain array
        HashMap<int, int> m;
        int real[500]; bool in[500] = {false};
        for (int i = 0; i < 20000; i++) {
            int k = rnd(500);
            if (rnd(3)) { m[k] = i; real[k] = i; in[k] = true; } else { CHECK(m.remove(k) == in[k]); in[k] = false; }
        }
        int count = 0;
        for (int k = 0; k < 500; k++) { int* v = m.find(k); CHECK((v != nullptr) == in[k]); if (v) { CHECK(*v == real[k]); count++; } }
        CHECK(count == m.size());
    }
    {   // AVL
        AvlMap<int, int> t;
        bool in[400] = {false};
        for (int i = 0; i < 4000; i++) { int k = rnd(400); if (rnd(5) < 3) { t.put(k, k * 2); in[k] = true; } else { t.erase(k); in[k] = false; } }
        checkAvl(t.root(), -1, 400);
        int rank = 0, last = -1;
        for (int k = 0; k < 400; k++) {
            CHECK((t.find(k) != nullptr) == in[k]);
            if (in[k]) { CHECK(t.kth(rank)->key == k); rank++; last = k; }
            auto* f = t.floor(k);
            CHECK(f ? f->key == last : last == -1);
        }
        CHECK(rank == t.size());
    }
    {   // Heap and Queue
        MinHeap<int> h;
        for (int i = 0; i < 500; i++) h.push(rnd(1000));
        int before = -1;
        while (!h.empty()) { int x = h.pop(); CHECK(x >= before); before = x; }
        Queue<int> q;
        int in = 0, out = 0;
        for (int i = 0; i < 3000; i++) { if (rnd(5) < 3 || q.empty()) q.enqueue(in++); else CHECK(q.dequeue() == out++); }
        CHECK(q.size() == in - out);
    }
    {   // LRU
        LruCache<int, int> c(3);
        c.put(1, 10); c.put(2, 20); c.put(3, 30);
        CHECK(*c.get(1) == 10);
        c.put(4, 40);                                   // 2 was used longest ago
        CHECK(!c.get(2) && c.get(1) && c.get(3) && c.get(4) && c.evictions == 1);
    }
    {   // Trie and edit distance
        Trie t;
        t.insert("heap", 1); t.insert("heapsort", 2); t.insert("hash", 3); t.insert("queue", 4);
        CHECK(t.withPrefix("hea").size() == 2 && t.withPrefix("h").size() == 3 && t.withPrefix("x").empty());
        Vec<int> table;
        CHECK(editDistance("kitten", "sitting", table) == 3 && editDistance("", "abc", table) == 3);
    }
    {   // QuadTree against checking everything
        QuadTree q;
        q.reset(Rect{0, 0, 1000, 1000});
        Vec<Rect> all;
        for (int i = 0; i < 300; i++) { Rect r{(double)rnd(900), (double)rnd(900), 5.0 + rnd(95), 5.0 + rnd(95)}; all.push(r); q.insert(r, i); }
        for (int i = 0; i < 300; i++) {
            double x = rnd(1000), y = rnd(1000);
            Vec<int> got;
            q.at(x, y, got);
            int want = 0;
            for (int k = 0; k < 300; k++) if (all[k].has(x, y)) { want++; CHECK(got.indexOf(k) >= 0); }
            CHECK(got.size() == want);
        }
        CHECK(q.checked < q.wouldCheck / 2);
    }
    {   // GapBuffer against Str
        GapBuffer g;
        Str s;
        for (int i = 0; i < 3000; i++) {
            int at = rnd(s.size() + 1);
            if (rnd(3)) { Str add = text(rnd(1000)); g.insert(at, add); s = s.sub(0, at) + add + s.sub(at); }
            else { int n = rnd(4); Str gone = g.erase(at, n); CHECK(gone == s.sub(at, n)); s = s.sub(0, at) + s.sub(at + n); }
        }
        CHECK(g.all() == s);
    }
    {   // Huffman
        Huffman h;
        Str s;
        for (int i = 0; i < 2000; i++) s += (char)("eeeeeeeeettttaaoins hrdlu\n{}"[rnd(28)]);
        Str packed = h.pack(s);
        CHECK(h.unpack(packed) == s);
        CHECK(h.bitsOut < h.bitsIn * 0.6);
        CHECK(h.unpack(h.pack("a")) == "a" && h.unpack(h.pack("zzzz")) == "zzzz");
        CHECK(h.unpack("broken").empty() && h.unpack("").empty() && h.unpack("9.65-1._A").empty());
    }
    {   // Graph
        Graph g(6);
        g.addEdge(0, 1, 7); g.addEdge(0, 2, 9); g.addEdge(0, 5, 14); g.addEdge(1, 2, 10); g.addEdge(1, 3, 15);
        g.addEdge(2, 3, 11); g.addEdge(2, 5, 2); g.addEdge(3, 4, 6); g.addEdge(4, 5, 9);
        Vec<int> order, d = g.dijkstra(0, &order);
        CHECK(d[4] == 20 && d[3] == 20 && d[5] == 11 && order[0] == 0 && order.size() == 6);
        int cost = 0;
        for (int e : g.kruskal()) cost += g.edges()[e].w;
        CHECK(cost == 7 + 9 + 2 + 9 + 6);
        Graph dag(4, true);
        dag.addEdge(2, 0); dag.addEdge(0, 1); dag.addEdge(1, 3);
        Vec<int> t = dag.topoOrder();
        CHECK(t.size() == 4 && t[0] == 2 && t[3] == 3);
        dag.addEdge(3, 2);
        CHECK(dag.topoOrder().size() < 4);
    }
    {   // Stack
        Stack<int> s;
        for (int i = 0; i < 10; i++) s.push(i);
        CHECK(s.pop() == 9 && s.top() == 8 && s.size() == 9);
    }
}
