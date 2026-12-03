// graph.h - weighted graph with adjacency lists, disjoint sets, and the
// classic algorithms the app itself uses: BFS order, topological order,
// Kruskal and Dijkstra.
#pragma once
#include "heap.h"
#include "queue.h"

// Disjoint sets with path compression and union by size.
class Dsu {
    Vec<int> parent, size_;

public:
    explicit Dsu(int n = 0) { for (int i = 0; i < n; i++) { parent.push(i); size_.push(1); } }
    int find(int x) {
        while (parent[x] != x) { parent[x] = parent[parent[x]]; x = parent[x]; }
        return x;
    }
    bool join(int a, int b) {
        a = find(a); b = find(b);
        if (a == b) return false;
        if (size_[a] < size_[b]) std::swap(a, b);
        parent[b] = a;
        size_[a] += size_[b];
        return true;
    }
    bool same(int a, int b) { return find(a) == find(b); }
};

class Graph {
public:
    struct Edge { int from, to, w; bool operator<(const Edge& o) const { return w < o.w; } };
    struct Link { int to, w, edge; };

private:
    Vec<Vec<Link>> adj;
    Vec<Edge> edges_;
    bool directed;

public:
    explicit Graph(int n = 0, bool dir = false) : directed(dir) { adj.resize(n); }
    int size() const { return adj.size(); }
    const Vec<Link>& links(int v) const { return adj[v]; }
    const Vec<Edge>& edges() const { return edges_; }
    int addNode() { adj.push(Vec<Link>()); return adj.size() - 1; }
    void addEdge(int a, int b, int w = 1) {
        int id = edges_.size();
        edges_.push(Edge{a, b, w});
        adj[a].push(Link{b, w, id});
        if (!directed) adj[b].push(Link{a, w, id});
    }

    // Kahn's algorithm: repeatedly take a node with nothing before it.
    Vec<int> topoOrder() const {
        Vec<int> need, out;
        need.resize(size());
        for (int i = 0; i < size(); i++) need[i] = 0;
        for (int i = 0; i < edges_.size(); i++) need[edges_[i].to]++;
        Queue<int> ready;
        for (int i = 0; i < size(); i++) if (!need[i]) ready.enqueue(i);
        while (!ready.empty()) {
            int v = ready.dequeue();
            out.push(v);
            for (const Link& l : adj[v]) if (--need[l.to] == 0) ready.enqueue(l.to);
        }
        return out;                     // shorter than size() means there is a cycle
    }
    // Steps from `start` to every node, -1 if it cannot be reached.
    Vec<int> bfs(int start) const {
        Vec<int> dist;
        dist.resize(size());
        for (int i = 0; i < size(); i++) dist[i] = -1;
        Queue<int> q;
        dist[start] = 0;
        q.enqueue(start);
        while (!q.empty()) {
            int v = q.dequeue();
            for (const Link& l : adj[v]) if (dist[l.to] < 0) { dist[l.to] = dist[v] + 1; q.enqueue(l.to); }
        }
        return dist;
    }
    // Minimum spanning tree: cheapest edges first, skip any that close a loop.
    Vec<int> kruskal() const {
        struct Pick { int w, id; bool operator<(const Pick& o) const { return w != o.w ? w < o.w : id < o.id; } };
        MinHeap<Pick> cheap;
        for (int i = 0; i < edges_.size(); i++) cheap.push(Pick{edges_[i].w, i});
        Dsu sets(size());
        Vec<int> tree;
        while (!cheap.empty()) {
            int e = cheap.pop().id;
            if (sets.join(edges_[e].from, edges_[e].to)) tree.push(e);
        }
        return tree;
    }
    // Shortest distances; `order` is the order nodes are settled in.
    Vec<int> dijkstra(int start, Vec<int>* order = nullptr) const {
        struct Best { int d, v; bool operator<(const Best& o) const { return d != o.d ? d < o.d : v < o.v; } };
        const int FAR = 1 << 29;
        Vec<int> dist;
        Vec<char> done;
        dist.resize(size());
        done.resize(size());
        for (int i = 0; i < size(); i++) { dist[i] = FAR; done[i] = 0; }
        MinHeap<Best> pq;
        dist[start] = 0;
        pq.push(Best{0, start});
        while (!pq.empty()) {
            Best b = pq.pop();
            if (done[b.v]) continue;
            done[b.v] = 1;
            if (order) order->push(b.v);
            for (const Link& l : adj[b.v])
                if (b.d + l.w < dist[l.to]) { dist[l.to] = b.d + l.w; pq.push(Best{dist[l.to], l.to}); }
        }
        return dist;
    }
};
