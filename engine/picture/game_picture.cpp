// game_picture.cpp - draws the state of every game level. Same things, same
// places as in the lessons, but now a click on them is a move.
#include "picture.h"

static void exam(Picture& p, const ExamGame& g) {
    int n = g.length.size(), row = n > 20 ? 16 : n;
    for (int i = 0; i < n; i++) {
        double x = (i % row - (row - 1) / 2.0) * (n > 20 ? 1.02 : 1.2), z = (i / row) * 2.3 - (n > 20 ? 3.4 : 0);
        bool in = i >= g.lo && i <= g.hi;
        Item& t = p.add(text("paper", i), "sheet", x, z, g.open[i] ? text(g.length[i]) : Str());
        t.sub = n > 20 && i % 4 ? Str() : text(i);
        t.look = g.open[i] && g.length[i] == g.target ? "done" : g.open[i] ? "now" : in ? "" : "off";
        t.act = i;
    }
}

static void plates(Picture& p, const PlatesGame& g) {
    p.add("pile", "table", 0, 0).sub = "your pile";
    p.add("washer", "table", -5, 0).sub = "clean plates";
    p.add("guests", "table", 5, 0).sub = "served";
    for (int i = 0; i < g.coming.size(); i++) { Item& it = p.add(text("p", g.coming[i]), "plate", -5, 0, text(g.coming[i])); it.y = 0.95 + i * 0.3; if (i == g.coming.size() - 1) { it.act = 0; it.look = "now"; } }
    int high = g.pile.size();
    for (const Stack<int>::Node* n = g.pile.topNode(); n; n = n->below) {       // from the top plate down
        Item& it = p.add(text("p", n->data), "plate", 0, 0, text(n->data));
        it.y = 0.95 + --high * 0.3;
        if (n == g.pile.topNode()) { it.act = 1; it.look = "now"; }
    }
    for (int i = 0; i < g.gone.size(); i++) { Item& it = p.add(text("p", g.gone[i]), "plate", 5, 0, text(g.gone[i])); it.y = 0.95 + i * 0.3; it.look = "done"; }
}

static void trail(Picture& p, const TrailGame& g) {
    auto X = [](int i) { return (i - 2.5) * 2.4; };
    auto Z = [](int i) { return i % 2 ? 0.5 : -0.5; };
    for (int i = 0; i < TrailGame::N; i++) {
        Item& it = p.add(text("n", i), "post", X(i), Z(i), text(i + 1));
        if (i == g.lostNode) it.look = "bad"; else if (g.next[i] == i - 1 && (i > 0 || g.prev >= 0)) it.look = "done";
        int to = g.next[i];
        if (to >= 0) { Link& l = p.join(text("a", i), X(i), Z(i), X(to), Z(to)); l.look = to < i ? "done" : ""; }
    }
    if (g.head >= 0) p.sign("head", X(g.head), Z(g.head) + 0.95);
    if (g.prev >= 0) p.sign("prev", X(g.prev), Z(g.prev) + 0.95);
    if (g.cur >= 0) p.sign("cur", X(g.cur), Z(g.cur) + 0.95);
    if (g.aheadSet && g.ahead >= 0) p.sign("next", X(g.ahead), Z(g.ahead) + 0.95);
}

static void lines(Picture& p, const LinesGame& g) {
    auto body = [&](const Str& id, double x, double z, int v) -> Item& { Item& it = p.add(id, "grad", x, z, text(v)); it.size = v; return it; };
    HashMap<int, int> twice;
    auto id = [&](int v) { int k = twice[v]++; return text("g", v, ".", k); };
    for (int i = 0; i < g.out.size(); i++) body(id(g.out[i]), (i - (g.out.size() - 1) / 2.0) * 1.15, -3, g.out[i]).look = "done";
    for (int s = 0; s < 2 && s < g.runs.size(); s++) {
        int from = s ? g.b : g.a;
        for (int i = from; i < g.runs[s].size(); i++) {
            Item& it = body(id(g.runs[s][i]), (s ? 1.3 : -1.3) + (s ? 1 : -1) * (i - from) * 1.15, 0.6, g.runs[s][i]);
            it.act = s;
            if (i == from) it.look = "now";
        }
    }
    if (!g.won) {                                       // names at the end of each line, so that it is clear which is which
        if (g.runs.size() > 1) {
            p.sign("left line", -1.3 - (g.runs[0].size() - g.a) * 1.15 - 0.6, 0.6);
            p.sign("right line", 1.3 + (g.runs[1].size() - g.b) * 1.15 + 0.6, 0.6);
        }
        p.sign("new line", g.out.empty() ? 0 : -(g.out.size() / 2.0) * 1.15 - 1, -3);
        if (g.runs.size() > 2) p.sign("waiting", -(g.runs.size() - 3) * 2.2 - (g.runs[2].size() / 2.0) * 0.95 - 1, 4);
    }
    for (int r = 2; r < g.runs.size(); r++)
        for (int i = 0; i < g.runs[r].size(); i++) body(id(g.runs[r][i]), ((r - 2) * 4.4 - (g.runs.size() - 3) * 2.2) + (i - (g.runs[r].size() - 1) / 2.0) * 0.95, 4, g.runs[r][i]).look = "off";
}

template <class Node> static void seatTree(const Vec<Node>& t, int n, int depth, double& edge, Vec<double>& x, Vec<double>& z) {
    if (n < 0) return;
    seatTree(t, t[n].left, depth + 1, edge, x, z);
    x[n] = edge; z[n] = depth * 2.05 - 3; edge += 1.45;
    seatTree(t, t[n].right, depth + 1, edge, x, z);
}

static void books(Picture& p, const BooksGame& g) {
    Vec<double> x, z;
    x.resize(g.tree.size()); z.resize(g.tree.size());
    double edge = 0;
    seatTree(g.tree, 0, 0, edge, x, z);
    for (double& v : x) v -= (edge - 1.45) / 2;
    for (int i = 0; i < g.tree.size(); i++) {
        for (int k : {g.tree[i].left, g.tree[i].right}) if (k >= 0) p.join(text("t", g.tree[k].key), x[i], z[i], x[k], z[k]);
        p.add(text("b", g.tree[i].key), "book", x[i], z[i], text(g.tree[i].key)).look = !g.won && i == g.at ? "now" : "";
    }
    if (!g.won) {
        Item& it = p.add(text("b", g.key()), "book", x[g.at] + 1.05, z[g.at] - 0.75, text(g.key()));
        it.y = 0.9;
        it.look = "aside";
        it.sub = "new";
    }
}

static void shelves(Picture& p, const ShelvesGame& g, int chosen) {
    Vec<double> x, z;
    x.resize(g.tree.size()); z.resize(g.tree.size());
    double edge = 0;
    seatTree(g.tree, g.root, 0, edge, x, z);
    for (double& v : x) v -= (edge - 1.45) / 2;
    for (int i = 0; i < g.tree.size(); i++) {
        for (int k : {g.tree[i].left, g.tree[i].right}) if (k >= 0) p.join(text("t", g.tree[k].key), x[i], z[i], x[k], z[k]).arrow = false;
        int b = g.balance(i);
        Item& it = p.add(text("b", g.tree[i].key), "book", x[i], z[i], text(g.tree[i].key));
        it.sub = b == 0 ? Str("level") : text(b > 0 ? "left +" : "right +", b > 0 ? b : -b);
        it.look = i == chosen ? "now" : b > 1 || b < -1 ? "bad" : "";
        it.act = i;
    }
}

static void patients(Picture& p, const WardGame& g) {
    int n = g.heap.size(), levels = 0;
    while ((1 << levels) - 1 < n) levels++;
    auto seat = [&](int i, double& x, double& z) {
        int level = 0;
        for (int k = i + 1; k > 1; k /= 2) level++;
        int many = 1 << level;
        x = (i - (many - 1) + 0.5) * 12.5 / many - 6.25;
        z = level * 2.35 - 3.2;
    };
    HashMap<int, int> twice;
    double x, z, px, pz;
    for (int i = 0; i < n; i++) {
        seat(i, x, z);
        int above = (i - 1) / 2;
        bool wrong = i > 0 && g.heap[i] > g.heap[above];
        if (i) { seat(above, px, pz); Link& l = p.join(text("s", i), px, pz, x, z); l.arrow = false; l.look = wrong ? "bad" : ""; }
        int k = twice[g.heap[i]]++;
        Item& it = p.add(text("v", g.heap[i], ".", k), "patient", x, z, text(g.heap[i]));
        it.look = wrong ? "bad" : i == 0 ? "done" : "";
        it.act = i;
    }
}

static void cars(Picture& p, const ParkingGame& g) {
    for (int s = 0; s < ParkingGame::BAYS; s++) {
        double x = (s - 5) * 1.55;
        Item& t = p.add(text("bay", s), "bay", x, 0);
        t.sub = text(s);
        t.act = s;
        if (g.bay[s]) { Item& c = p.add(text("car", g.bay[s]), "car", x, 0, g.storing() || g.won ? text(g.bay[s]) : Str("?")); c.act = s; }
    }
    if (!g.won && g.storing()) { Item& c = p.add(text("car", g.plate()), "car", 0, 4, text(g.plate())); c.look = "aside"; }
}

static void courses(Picture& p, const SemesterGame& g) {
    static const double at[SemesterGame::N][2] = {{8, 30}, {8, 74}, {28, 18}, {28, 50}, {48, 62}, {50, 34}, {70, 88}, {92, 70}, {72, 46}, {93, 30}};
    auto X = [&](int i) { return (at[i][0] - 50) * 0.155; };
    auto Z = [&](int i) { return (at[i][1] - 52) * 0.1; };
    for (const Graph::Edge& e : g.needs.edges()) { Link& l = p.join(text("n", e.from, ".", e.to), X(e.from), Z(e.from), X(e.to), Z(e.to)); l.look = g.when[e.from] >= 0 && g.when[e.from] < g.semester ? "done" : ""; }
    for (int i = 0; i < SemesterGame::N; i++) {
        Item& it = p.add(text("c", i), "course", X(i), Z(i), SemesterGame::COURSE[i]);
        bool now = g.now.indexOf(i) >= 0;
        it.sub = now ? Str("this semester") : g.when[i] >= 0 ? text("semester ", g.when[i]) : g.ready(i) ? Str("ready") : Str();
        it.look = now ? "now" : g.when[i] >= 0 ? "done" : g.ready(i) ? "" : "off";
        it.act = i;
    }
}

static double gx(const Point2& q) { return (q.x - 50) * 0.15; }
static double gz(const Point2& q) { return (q.y - 50) * 0.098; }

static void cables(Picture& p, const PowerGame& g) {
    Dsu sets(g.map.size());
    for (int i = 0; i < g.on.size(); i++) if (g.on[i]) sets.join(g.map.edges()[i].from, g.map.edges()[i].to);
    for (int i = 0; i < g.on.size(); i++) {
        const Graph::Edge& e = g.map.edges()[i];
        Link& l = p.join(text("e", i), gx(g.place[e.from]), gz(g.place[e.from]), gx(g.place[e.to]), gz(g.place[e.to]));
        l.arrow = false;
        l.text = text(e.w);
        l.look = g.on[i] ? "done" : "ghost";
        l.act = i;
    }
    for (int i = 0; i < g.map.size(); i++) p.add(text("h", i), "house", gx(g.place[i]), gz(g.place[i])).look = sets.same(i, 0) && g.lit() > 1 ? "done" : "";
}

static void stops(Picture& p, const ShuttleGame& g) {
    for (int i = 0; i < g.map.edges().size(); i++) {
        const Graph::Edge& e = g.map.edges()[i];
        Link& l = p.join(text("e", i), gx(g.place[e.from]), gz(g.place[e.from]), gx(g.place[e.to]), gz(g.place[e.to]));
        l.arrow = false;
        l.text = text(e.w);
        if ((g.from[e.to] == e.from && g.done[e.to]) || (g.from[e.from] == e.to && g.done[e.from])) l.look = "done";
    }
    for (int i = 0; i < g.map.size(); i++) {
        Item& it = p.add(text("s", i), "stop", gx(g.place[i]), gz(g.place[i]), ShuttleGame::STOP[i]);
        bool known = g.dist[i] < 1 << 20;
        it.sub = known ? text(g.dist[i], " min") : Str("no way yet");
        it.look = g.done[i] ? "done" : known ? "now" : "";
        it.act = i;
    }
}

static void piles(Picture& p, const RadioGame& g, int chosen) {
    struct Walk { Picture& p; const RadioGame& g; double edge = 0;
        double go(int n, int depth, int act, int top, Vec<int>& ids) {
            const RadioGame::Node& k = g.nodes[n];
            double x;
            if (k.left < 0) { x = edge; edge += 1.3; }
            else { double a = go(k.left, depth + 1, act, top, ids), b = go(k.right, depth + 1, act, top, ids); x = (a + b) / 2; }
            Item& it = p.add(text("w", n), "card", x, depth * 1.85 - 2.4, text(k.weight));
            if (k.letter && k.left < 0) it.sub = k.letter == ' ' ? Str("space") : Str(&k.letter, 1);
            it.act = act;
            it.look = act == top ? "now" : depth == 0 ? "" : "off";
            ids.push(n);
            return x;
        }
    } w{p, g};
    Vec<int> ids;
    for (int i = 0; i < g.piles.size(); i++) { w.go(g.piles[i], 0, i, chosen, ids); w.edge += 0.35; }
    double mid = (w.edge - 1.65) / 2;
    HashMap<int, int> at;
    for (int i = 0; i < p.items.size(); i++) { p.items[i].x -= mid; at[ids[i]] = i; }
    for (int n : ids) for (int k : {g.nodes[n].left, g.nodes[n].right}) if (k >= 0) { const Item &a = p.items[at[n]], &b = p.items[at[k]]; p.join(text("j", k), a.x, a.z, b.x, b.z).arrow = false; }
}

Picture gamePicture(int level, const Game& game, int chosen) {
    Picture p;
    switch (level) {
        case EXAM: exam(p, (const ExamGame&)game); break;
        case PLATES: plates(p, (const PlatesGame&)game); break;
        case TRAIL: trail(p, (const TrailGame&)game); break;
        case LINES: lines(p, (const LinesGame&)game); break;
        case BOOKS: books(p, (const BooksGame&)game); break;
        case SHELVES: shelves(p, (const ShelvesGame&)game, chosen); break;
        case WARD: patients(p, (const WardGame&)game); break;
        case PARKING: cars(p, (const ParkingGame&)game); break;
        case SEMESTER: courses(p, (const SemesterGame&)game); break;
        case POWER: cables(p, (const PowerGame&)game); break;
        case SHUTTLE: stops(p, (const ShuttleGame&)game); break;
        case RADIO: piles(p, (const RadioGame&)game, chosen); break;
    }
    return p;
}
