// campus.cpp - see campus.h
#include "campus.h"
#include "../ds/heap.h"
#include "../ds/queue.h"
#include "../learn/lesson.h"

static Vec<double> numbers(const Str& s) {              // "1,2 3,4" -> 1 2 3 4
    Vec<double> out;
    const char* p = s.c();
    while (*p) {
        char* end;
        double d = strtod(p, &end);
        if (end == p) { p++; continue; }
        out.push(d);
        p = end;
    }
    return out;
}

Campus::Campus(const Str& map, const Str& placeList) {
    HashMap<Str, int> corner;                           // "x,z" -> crossing
    for (const Str& line : split(map, '\n')) {
        Vec<Str> f = split(line, '|');
        if (f[0] == "border") border = numbers(f[1]);
        else if (f[0] == "building") { Outline o; o.name = f[1]; o.size = atof(f[2].c()); o.xz = numbers(f[3]); buildings.push(o); }
        else if (f[0] == "area") { Outline o; o.kind = f[1]; o.name = f[2]; o.xz = numbers(f[3]); areas.push(o); }
        else if (f[0] == "road") {
            Outline o; o.size = atof(f[1].c()); o.name = f[2]; o.xz = numbers(f[3]);
            int before = -1;
            for (int i = 0; i < o.xz.size(); i += 2) {
                char key[40];
                snprintf(key, 40, "%.1f,%.1f", o.xz[i], o.xz[i + 1]);
                int* had = corner.find(key);
                int c = had ? *had : streets.addNode();
                if (!had) { corner[key] = c; cx.push(o.xz[i]); cz.push(o.xz[i + 1]); }
                if (before >= 0 && before != c) streets.addEdge(before, c, (int)(std::hypot(cx[c] - cx[before], cz[c] - cz[before]) * 100) + 1);
                before = c;
            }
            roads.push(o);
        }
    }
    // Some footpaths are not joined to anything. Keep to the biggest connected part.
    Dsu sets(streets.size());
    for (const Graph::Edge& e : streets.edges()) sets.join(e.from, e.to);
    HashMap<int, int> size;
    int big = 0;
    for (int i = 0; i < streets.size(); i++) { int r = sets.find(i); if (++size[r] > size[sets.find(big)]) big = r; }
    for (int i = 0; i < streets.size(); i++) reachable.push(sets.same(i, big));

    for (const Str& line : split(placeList, '\n')) {
        if (line.empty() || line[0] == '#') continue;
        Vec<Str> f = split(line, '|');
        Place p;
        p.id = f[0]; p.name = f[1]; p.learn = f[2]; p.x = atof(f[3].c()); p.z = atof(f[4].c()); p.about = f[7];
        for (const Str& s : split(f[5], ' ')) if (!s.empty()) p.lessons.push(s);
        for (const Str& s : split(f[6], ' ')) if (!s.empty() && s != "-") p.levels.push(atoi(s.c()));
        places.push(p);
        targets.push(Target{p.name, p.learn, p.id, p.x, p.z});
    }
    for (const Outline& b : buildings) {
        if (b.name.empty() || b.name[0] == '2' || (b.name[0] & 0x80)) continue;
        double x = 0, z = 0;
        for (int i = 0; i < b.xz.size(); i += 2) { x += b.xz[i]; z += b.xz[i + 1]; }
        x /= b.xz.size() / 2; z /= b.xz.size() / 2;
        bool had = false;
        for (const Target& t : targets) if (t.name == b.name || std::hypot(t.x - x, t.z - z) < 12) had = true;
        if (!had) targets.push(Target{b.name, "", "", x, z});
    }
    // Every word of a name can be the start of a search: "library" finds "Central Library".
    for (int i = 0; i < targets.size(); i++)
        for (const Str& s : {targets[i].name, targets[i].sub}) {
            Str t = s.lower();
            for (int k = 0; k < t.size(); k++) if (k == 0 || t[k - 1] == ' ') index.insert(t.sub(k), i);
        }
}

int Campus::nearest(double x, double z) const {
    int best = 0;
    double d = 1e18;
    for (int i = 0; i < cx.size(); i++) {
        if (!reachable[i]) continue;
        double e = (cx[i] - x) * (cx[i] - x) + (cz[i] - z) * (cz[i] - z);
        if (e < d) { d = e; best = i; }
    }
    return best;
}

Route Campus::route(int from, int to, Way how) const {
    struct Best { int d, v; bool operator<(const Best& o) const { return d != o.d ? d < o.d : v < o.v; } };
    const int FAR = 1 << 30;
    Vec<int> dist, parent;
    Vec<char> done;
    for (int i = 0; i < streets.size(); i++) { dist.push(FAR); parent.push(-1); done.push(0); }
    // A* also looks at how far the crow would still have to fly. Dijkstra does not.
    auto hope = [&](int v) { return how == ASTAR ? (int)(std::hypot(cx[v] - cx[to], cz[v] - cz[to]) * 100) : 0; };
    Route r;
    MinHeap<Best> next;
    Queue<int> line;
    dist[from] = 0;
    if (how == BREADTH) line.enqueue(from); else next.push(Best{hope(from), from});
    while (how == BREADTH ? !line.empty() : !next.empty()) {
        int v = how == BREADTH ? line.dequeue() : next.pop().v;
        if (done[v]) continue;
        done[v] = 1;
        r.seen.push(v);
        r.seenFrom.push(parent[v]);
        if (v == to) break;
        for (const Graph::Link& l : streets.links(v)) {
            int d = how == BREADTH ? dist[v] + 1 : dist[v] + l.w;
            if (d >= dist[l.to]) continue;
            dist[l.to] = d;
            parent[l.to] = v;
            if (how == BREADTH) line.enqueue(l.to); else next.push(Best{d + hope(l.to), l.to});
        }
    }
    if (!done[to]) return r;
    for (int v = to; v >= 0; v = parent[v]) r.path.push(v);
    for (int a = 0, b = r.path.size() - 1; a < b; a++, b--) std::swap(r.path[a], r.path[b]);
    for (int i = 1; i < r.path.size(); i++) r.metres += std::hypot(cx[r.path[i]] - cx[r.path[i - 1]], cz[r.path[i]] - cz[r.path[i - 1]]);
    return r;
}

Vec<int> Campus::search(const Str& typed) const {
    Vec<int> found;
    Str t = trim(typed).lower();
    if (t.empty()) return found;
    Vec<int> hits = index.withPrefix(t);
    if (hits.empty() && t.size() > 2) {                 // a spelling mistake: the closest names by edit distance
        struct Near { int d, i; bool operator<(const Near& o) const { return d != o.d ? d < o.d : i < o.i; } };
        MinHeap<Near> near;
        Vec<int> table;
        for (int i = 0; i < targets.size(); i++)
            for (const Str& s : {targets[i].name, targets[i].sub})
                for (const Str& w : split(s.lower(), ' ')) near.push(Near{editDistance(t, w.sub(0, t.size() + 1), table), i});
        while (!near.empty() && near.top().d <= t.size() / 3 + 1 && hits.size() < 6) hits.push(near.pop().i);
    }
    Vec<char> had;
    had.resize(targets.size());
    for (char& c : had) c = 0;
    for (int pass = 0; pass < 2; pass++)                // the 16 learning places first
        for (int i : hits) if (!had[i] && targets[i].place.empty() == (pass == 1)) { had[i] = 1; found.push(i); }
    return found;
}
