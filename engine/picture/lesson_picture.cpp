// lesson_picture.cpp - turns the memory of the running C++ program into a picture.
// There are two of them. On the campus an array becomes rooms in a row and a
// linked list becomes signposts. The flat one is the diagram from a textbook:
// boxes, circles and arrows. Both use the same ids, so a box can become a student.
#include "picture.h"

namespace {

// which place of the campus a lesson lives in decides what its values look like
struct Skin { const char *lesson, *tile, *thing; };
const Skin SKINS[] = {
    {"array", "room", "person"}, {"search", "desk", "paper"}, {"sorting", "", "grad"}, {"queue", "spot", "person"}, {"stack", "", "plate"},
    {"singly", "", "post"}, {"doubly", "", "post"}, {"circular", "", "post"}, {"bst", "", "book"}, {"avl", "", "book"}, {"trie", "", "letter"},
    {"heap", "", "patient"}, {"segment", "", "card"}, {"chaining", "lane", "car"}, {"probing", "bay", "car"}, {"traverse", "", "stop"},
    {"dijkstra", "", "stop"}, {"spanning", "", "house"}, {"dsu", "", "person"}, {"topo", "", "course"}, {"hanoi", "", "disk"},
    {"recursion", "", "call"}, {"queens", "square", "queen"}, {"dp", "square", "card"}, {"huffman", "", "card"},
    {"sorting2", "", "grad"}, {"search2", "desk", "paper"}, {"tricks", "room", "person"}, {"deque", "spot", "person"},
    {"infix", "", "plate"}, {"postfix", "", "plate"}, {"lists2", "", "post"}, {"tree2", "", "book"}, {"graphs2", "", "stop"},
    {"dp2", "square", "card"}, {"backtrack", "", "call"},
};
const Skin& skinOf(const Str& lesson) {
    for (const Skin& s : SKINS) if (lesson == s.lesson) return s;
    static const Skin plain = {"", "cell", "card"};
    return plain;
}
const double GAP = 1.5;                                 // from one place in a row to the next

struct Var { int name; Type* type; int addr; };

class Painter {
    const Vm& vm;
    const Lesson& lesson;
    const Skin& skin;
    const Step& step;
    const bool flat;                                    // the textbook diagram
    Picture pic;
    HashMap<int, int> touched;                          // address -> 1 read, 2 written, in this step
    Vec<Var> here, outside;                             // variables of the running function, and of the ones waiting for it

public:
    Painter(const Vm& m, const Lesson& l, bool f) : vm(m), lesson(l), skin(skinOf(l.id)), step(m.steps[m.at]), flat(f) {
        for (int i = step.touchFrom; i < step.touchTo; i++) {
            int& t = touched[vm.touches[i].addr];
            if (vm.touches[i].write) t = 2; else if (t == 0) t = 1;
        }
        bool inside = true;
        for (const Scope* s = step.scope; s; s = s->below) {
            if (s->type) (inside ? here : outside).push(Var{s->name, s->type, s->addr});
            if (s->frame) inside = false;
        }
    }

    Picture paint() {
        const Str& v = lesson.view;
        Vec<Str> a = split(lesson.viewArgs, ' ');
        if (v == "boxes") boxes(a[0], a[1]);
        else if (v == "bars") bars(a[0], a[1]);
        else if (v == "ring") ring(a[0], a[1], a[2]);
        else if (v == "stack") pile(a[0], a[1]);
        else if (v == "heap") heap(a[0], a[1]);
        else if (v == "towers") towers(a[0]);
        else if (v == "graph" || v == "digraph") graph(a, v == "digraph");
        else if (v == "forest") forest(a[0], a[1]);
        else if (v == "grid" || v == "board") grid(a[0], v == "board");
        else if (lesson.open == "calls") calls();
        else free();
        return pic;
    }

private:
    const char* as(const char* campus, const char* plain) const { return flat ? plain : campus; }
    double pick(double campus, double plain) const { return flat ? plain : campus; }
    // the name of a whole array, left of it
    void title(const Str& name, double x, double z) { if (flat) pic.add(text("name ", name), "name", x, z, name); else pic.sign(name, x, z); }
    static constexpr double STEP = 1.06;                // from one box to the next in the diagram

    // ---- reading memory ----
    const Cell& cell(int addr) const { return vm.mem.cells[addr]; }
    int num(int addr) const { return cell(addr).kind == 'd' ? (int)cell(addr).d : cell(addr).i; }
    const char* look(int addr, const char* rest = "") const { const int* t = touched.find(addr); return !t ? rest : *t == 2 ? "set" : "now"; }
    const Global* global(const Str& n) const { return vm.findGlobal(n.c()); }
    // "8", or the value of a global such as n or SIZE
    int count(const Str& s) const { if (s[0] >= '0' && s[0] <= '9') return atoi(s.c()); const Global* g = global(s); return g ? num(g->addr) : 0; }
    const Var* var(const char* n) const { int id = names.id(n); for (const Var& v : here) if (v.name == id) return &v; return nullptr; }
    Str value(const Type* t, int addr) const { return cell(addr).kind == 'u' ? Str("?") : vm.showPlain(t, cell(addr)); }
    bool last() const { return vm.at == vm.steps.size() - 1; }

    static bool among(const Str& n, const char* const* list) { for (; *list; list++) if (n == *list) return true; return false; }
    // i, low, mid ...: the variables that say "this place in the array"
    template <class F> void markers(int len, F at) {
        static const char* const INDEX[] = {"i", "j", "k", "low", "mid", "high", "left", "right", "index", "smallest", "best", "wall", "at", "child", "parent", "l", "r", "m1", "m2", "prev", "start", "end", "lo", "hi", nullptr};
        for (int n = here.size() - 1; n >= 0; n--) {
            const Var& v = here[n];
            if (v.type->kind != K_INT || cell(v.addr).kind == 'u' || !among(names.of(v.name), INDEX)) continue;
            int i = num(v.addr);
            if (i >= 0 && i < len) at(names.of(v.name), i);
        }
    }
    // temp, key ...: a value that the code is holding in its hand
    bool inHand(double z, const char* kind) {
        static const char* const HAND[] = {"temp", "key", "value", "pivot", "largest", "item", "old", nullptr};
        Vec<const Var*> held;
        for (int n = here.size() - 1; n >= 0; n--) if (here[n].type->scalar() && here[n].type->kind != K_PTR && cell(here[n].addr).kind != 'u' && among(names.of(here[n].name), HAND)) held.push(&here[n]);
        for (int i = 0; i < held.size(); i++) {
            double x = (i - (held.size() - 1) / 2.0) * 2.4;
            Str v = value(held[i]->type, held[i]->addr);
            Item& it = pic.add(who(v), kind, x, z, v);
            it.look = look(held[i]->addr, "aside");
            if (kind[0] == 'g') it.size = num(held[i]->addr);
            pic.sign(names.of(held[i]->name), x, z);
        }
        return !held.empty();
    }
    HashMap<Str, int> seen;
    // The same value keeps the same body, so a swap looks like two people who change places.
    Str who(const Str& v) { int k = seen[v]++; return text("v", v, ".", k); }

    // ---- arrays ----
    void boxes(const Str& array, const Str& size) {
        const Global* a = global(array);
        if (!a) return;
        int len = a->type->len, n = count(size);
        bool table = lesson.id == "probing";            // 0 is an empty place, -1 is a place that was emptied
        const double gap = flat ? STEP : len > 12 ? 1.3 : GAP;
        double x0 = -(len - 1) * gap / 2;
        inHand(3.1, as(skin.thing, "value"));
        if (flat) title(array, x0 - 0.8, 0);
        const Var *low = var("low"), *high = var("high");
        for (int i = 0; i < len; i++) {
            int at = a->addr + i, v = num(at);
            bool out = low && high && (i < num(low->addr) || i > num(high->addr));
            Item& t = pic.add(text("tile", i), as(skin.tile, "cell"), x0 + i * gap, 0);
            t.sub = text(i);
            t.look = out ? "off" : look(at);
            if (table ? v == 0 : i >= n) continue;
            if (table && v < 0) { pic.add(text("gone", i), as("cone", "value"), x0 + i * gap, 0, flat ? "-1" : "deleted").look = as("", "off"); continue; }
            Item& it = pic.add(who(text(v)), as(skin.thing, "value"), x0 + i * gap, 0, text(v));
            it.look = out ? "off" : look(at);
        }
        markers(len, [&](const Str& name, int i) { pic.sign(name, x0 + i * gap, pick(1.25, 0)); });
    }

    void bars(const Str& array, const Str& size) {
        const Global* a = global(array);
        if (!a) return;
        int n = count(size);
        const double gap = pick(GAP, STEP);
        double x0 = -(n - 1) * gap / 2;
        bool sorted = last() && !step.note.empty();
        for (int i = 1; i < n; i++) if (num(a->addr + i - 1) > num(a->addr + i)) sorted = false;
        bool held = inHand(2.9, as(skin.thing, "value"));
        if (flat) title(array, x0 - 0.8, 0);
        for (int i = 0; i < n; i++) {
            int at = a->addr + i;
            if (flat) pic.add(text("tile", i), "cell", x0 + i * gap, 0).sub = text(i);
            Item& it = pic.add(who(text(num(at))), as(skin.thing, "bar"), x0 + i * gap, 0, text(num(at)));
            it.size = num(at);
            it.look = look(at, sorted ? "done" : "");
        }
        markers(n, [&](const Str& name, int i) { pic.sign(name, x0 + i * gap, pick(1.1, 0)); });
        otherArrays(a->addr, flat ? (held ? 5 : 3) : 6);
    }
    // arrays that live inside the running function, such as the spare one of merge sort
    void otherArrays(int not_, double z) {
        for (int n = here.size() - 1; n >= 0; n--) {
            const Var& v = here[n];
            if (v.type->kind != K_ARRAY || !v.type->elem->scalar() || v.addr == not_) continue;
            int len = v.type->len, used = 0;
            for (int i = 0; i < len; i++) if (cell(v.addr + i).kind != 'u') used = i + 1;
            if (used == 0) used = 1;
            const int ROW = 12;                         // long arrays go on in the next row
            const double gap = pick(1.2, STEP), high = pick(1.3, 1.6);
            double x0 = -((used < ROW ? used : ROW) - 1) * gap / 2;
            for (int i = 0; i < used; i++) {
                Item& it = pic.add(text("spare", names.of(v.name), i), "cell", x0 + i % ROW * gap, z + i / ROW * high, value(v.type->elem, v.addr + i));
                it.sub = text(i);
                it.look = look(v.addr + i);
            }
            title(names.of(v.name), x0 - pick(1.3, 0.8), z);
            z += 1.9 + (used - 1) / ROW * high;
        }
    }

    void ring(const Str& array, const Str& front, const Str& rear) {
        const Global *a = global(array), *f = global(front), *r = global(rear);
        if (!a || !f || !r) return;
        int len = a->type->len;
        if (flat) {
            double x0 = -(len - 1) * STEP / 2;
            title(array, x0 - 0.8, 0);
            for (int i = 0; i < len; i++) { Item& t = pic.add(text("tile", i), "cell", x0 + i * STEP, 0); t.sub = text(i); t.look = look(a->addr + i); }
            bool counts = rear == "count";              // a queue that counts leaves the old value where it was
            for (int i = 0; i < len; i++) if (int v = num(a->addr + i)) {
                bool old = counts && (i - num(f->addr) + len) % len >= num(r->addr);
                pic.add(who(text(v)), "value", x0 + i * STEP, 0, text(v)).look = look(a->addr + i, old ? "off" : "");
            }
            Link& l = pic.join("wrap", x0 + (len - 1) * STEP, 0, x0, 0);
            l.bend = 1.5; l.look = "off"; l.text = "after the last place comes place 0";
            for (const Global* g : {f, r}) if (num(g->addr) >= 0 && !(counts && g == r)) pic.sign(names.of(g->name), x0 + num(g->addr) * STEP, 0);
            if (const Var* v = var("value")) if (cell(v->addr).kind != 'u' && !seen.has(value(v->type, v->addr))) {
                pic.add(who(value(v->type, v->addr)), "value", 0, 2.9, value(v->type, v->addr)).look = "aside";
                pic.sign("value", 0, 2.9);
            }
            return;
        }
        pic.add("counter", "counter", 0, 0);
        auto spot = [&](int i, double far, double& x, double& z) { double t = -1.5708 + i * 6.28318 / len; x = std::cos(t) * far; z = std::sin(t) * far * 0.86; };
        double x, z;
        for (int i = 0; i < len; i++) {
            spot(i, 3.5, x, z);
            Item& t = pic.add(text("tile", i), "spot", x, z);
            t.sub = text(i);
            t.look = look(a->addr + i);
        }
        for (int i = 0; i < len; i++) {
            int v = num(a->addr + i);
            if (v == 0) continue;
            spot(i, 3.5, x, z);
            Item& it = pic.add(who(text(v)), skin.thing, x, z, text(v));
            it.look = look(a->addr + i);
        }
        if (num(f->addr) >= 0) { spot(num(f->addr), 4.9, x, z); pic.sign(front, x, z); }
        if (num(r->addr) >= 0) { spot(num(r->addr), 4.9, x, z); pic.sign(rear, x, z); }
        if (const Var* v = var("value")) if (cell(v->addr).kind != 'u') {
            Str t = value(v->type, v->addr);
            if (!seen.has(t)) { Item& it = pic.add(who(t), skin.thing, 6.6, 2.6, t); it.look = "aside"; pic.sign("value", 6.6, 3.5); }
        }
    }

    void pile(const Str& array, const Str& top) {
        const Global *a = global(array), *t = global(top);
        if (!a || !t) return;
        int n = num(t->addr) + 1;
        if (flat) {
            int tall = n + 1 < 5 ? 5 : n + 1;
            if (tall > a->type->len) tall = a->type->len;
            title(array, 0, 1);
            for (int i = 0; i < tall; i++) pic.add(text("tile", i), "slot", 0, -i * STEP).sub = text(i);
            for (int i = 0; i < n; i++) pic.add(text("plate", i), "value", 0, -i * STEP, value(a->type->elem, a->addr + i)).look = look(a->addr + i);
            pic.sign("top", 0, n > 0 ? -(n - 1) * STEP : STEP);
            letters(2.6);
            if (const Var* v = var("item")) if (v->type->kind == K_CHAR && !var("code") && cell(v->addr).kind != 'u') {
                pic.add("hand", "value", 3.4, 0, value(v->type, v->addr)).look = "aside";
                pic.sign("item", 3.4, 0);
            }
            return;
        }
        pic.add("table", "table", 0, 0);
        for (int i = 0; i < n; i++) {
            Item& it = pic.add(text("plate", i), "plate", 0, 0, value(a->type->elem, a->addr + i));
            it.y = 0.95 + i * 0.3;
            it.look = look(a->addr + i);
        }
        Item& m = pic.add("top", "pointer", 0, 0, text("top = ", num(t->addr)));
        m.y = 0.95 + (n > 0 ? n - 1 : 0) * 0.3;
        m.look = look(t->addr);
        letters(3.4);
        if (const Var* v = var("item")) if (v->type->kind == K_CHAR && !var("code")) {
            Item& it = pic.add("hand", "plate", 3.2, 0.6, value(v->type, v->addr));
            it.y = 0.1; it.look = "aside"; pic.sign("item", 3.2, 1.5);
        }
    }
    // a word that the code is reading letter by letter
    void letters(double z) {
        for (int n = here.size() - 1; n >= 0; n--) {
            if (here[n].type->kind != K_STRING || cell(here[n].addr).kind != 's') continue;
            Str w = vm.stringAt(cell(here[n].addr).i);
            if (w.empty() || w.size() > 16) continue;
            const Var* i = var("i");
            double x0 = -(w.size() - 1) * 0.5;
            for (int k = 0; k < w.size(); k++) {
                Item& it = pic.add(text("word", n, ".", k), as("tab", "letter"), x0 + k, z, w.sub(k, 1));
                it.look = i && cell(i->addr).kind != 'u' && num(i->addr) == k ? "now" : i && num(i->addr) > k ? "off" : "";
            }
            title(names.of(here[n].name), x0 - pick(1.2, 0.8), z);
            z += 1.5;
        }
    }

    // a tree that lives in an array: the children of i are 2i+1 and 2i+2
    void seat(int i, int levels, double wide, double& x, double& z) const {
        int level = 0;
        for (int k = i + 1; k > 1; k /= 2) level++;
        int first = (1 << level) - 1, many = 1 << level;
        x = (i - first + 0.5) * wide / many - wide / 2;
        z = flat ? level * 1.5 : (level - (levels - 1) / 2.0) * 2.35 - 0.6;
    }
    void heap(const Str& array, const Str& size) {
        const Global* a = global(array);
        if (!a) return;
        int n = count(size), levels = 0;
        while ((1 << levels) - 1 < n) levels++;
        double wide = flat ? (1 << levels) * 0.66 : levels >= 4 ? 13.6 : levels == 3 ? 10.5 : 7, x, z, px, pz;
        for (int i = 1; i < n; i++) {
            seat(i, levels, wide, x, z);
            seat((i - 1) / 2, levels, wide, px, pz);
            Link& l = pic.join(text("branch", i), px, pz, x, z);
            l.arrow = false;
            if (*look(a->addr + i) && *look(a->addr + (i - 1) / 2)) l.look = "now";
        }
        bool patients = lesson.id == "heap";
        for (int i = 0; i < n; i++) {
            seat(i, levels, wide, x, z);
            Str v = text(num(a->addr + i));
            Item& it = pic.add(patients ? who(v) : text("n", i), as(skin.thing, "node"), x, z, v);
            it.sub = text(i);
            it.look = look(a->addr + i);
        }
        if (flat) {                                     // the same numbers again, the way they really lie in memory
            double row = levels * 1.5 + 0.5, x0 = -(n - 1) * STEP / 2;
            title(array, x0 - 0.8, row);
            for (int i = 0; i < n; i++) { Item& it = pic.add(text("row", i), "cell", x0 + i * STEP, row, text(num(a->addr + i))); it.sub = text(i); it.look = look(a->addr + i); }
            inHand(row + 2.2, "value");
        } else inHand(levels * 1.2 + 2.2, skin.thing);
        markers(n, [&](const Str& name, int i) { seat(i, levels, wide, x, z); pic.sign(name, x, z + pick(0.95, 0)); });
    }

    void towers(const Str& array) {
        const Global* p = global(array);
        if (!p) return;
        int pegs = p->type->len, deep = p->type->elem->len;
        for (int i = 0; i < pegs; i++) {
            double x = (i - 1) * 4.3;
            Item& pole = pic.add(text("pole", i), as("pole", "peg"), x, 0);
            pole.sub = text(i);
            if (flat) pole.size = deep;
            for (int k = 0; k < deep; k++) {
                int at = p->addr + i * deep + k, d = num(at);
                if (d <= 0) continue;
                Item& it = pic.add(text("disk", d), "disk", x, 0, text(d));
                if (flat) it.z = -0.3 - k * 0.56; else it.y = 0.16 + k * 0.42;
                it.size = d;
                it.look = look(at);
            }
        }
    }

    // ---- graphs ----
    void graph(const Vec<Str>& arg, bool directed) {
        const Global* g = global(arg[0]);
        if (!g) return;
        int n = count(arg[1]);
        Vec<double> x, z;
        for (int i = 0; i < n; i++) {
            int comma = arg[3 + i].find(",");
            x.push((atof(arg[3 + i].c()) - 50) * pick(0.145, 0.105));
            z.push((atof(arg[3 + i].sub(comma + 1).c()) - 50) * pick(0.098, 0.07));
        }
        int wide = g->type->elem->len;
        auto list = [&](const char* name, int i) { const Global* q = global(name); return q && i < q->type->len ? q->addr + i : -1; };
        const Global* used = global("used");
        bool weights = !directed && lesson.id != "traverse" && lesson.id != "graphs2";
        const Var *u = var("u"), *v = var("v");
        bool begun = false;                             // before the first run all lists are 0, which means nothing yet
        for (const char* name : {"dist", "waiting", "done", "visited", "leader", "group", "side"}) for (int i = 0; i < n; i++) { int at = list(name, i); if (at >= 0 && num(at) > 0) begun = true; }
        for (int i = 0; i < n; i++) for (int j = directed ? 0 : i + 1; j < n; j++) {
            int at = g->addr + i * wide + j, w = num(at);
            if (w == 0 || (w >= 999)) continue;
            Link& l = pic.join(text("road", i, ".", j), x[i], z[i], x[j], z[j]);
            l.arrow = directed;
            if (weights) l.text = text(w);
            int pi = list("parent", i), pj = list("parent", j);
            bool tree = (pi >= 0 && cell(pi).kind == 'i' && num(pi) == j) || (pj >= 0 && cell(pj).kind == 'i' && num(pj) == i);
            if (used && (num(used->addr + i * used->type->elem->len + j) || num(used->addr + j * used->type->elem->len + i))) tree = true;
            if (tree && begun) l.look = "done";
            if (*look(at) || *look(g->addr + j * wide + i)) l.look = u && v ? "now" : l.look;
        }
        for (int i = 0; i < n; i++) {
            Item& it = pic.add(text("n", i), as(skin.thing, "node"), x[i], z[i], !flat && i < lesson.labels.size() ? lesson.labels[i] : text(i));
            int d = list("dist", i), w = list("waiting", i), f = list("done", i), s = list("visited", i), lead = list("leader", i);
            if (d >= 0 && begun && cell(d).kind == 'i') it.sub = num(d) >= 999 ? Str("no way yet") : num(d) < 0 ? Str() : text(num(d), lesson.id == "dijkstra" ? " min" : lesson.id == "traverse" ? (num(d) == 1 ? " stop away" : " stops away") : "");
            if (w >= 0 && begun && cell(w).kind == 'i') it.sub = num(w) == 0 ? Str("ready") : text("needs ", num(w));
            if (lead >= 0 && cell(lead).kind == 'i' && used && step.line > 60) it.sub = text("group ", num(lead));
            bool finished = (f >= 0 && num(f) > 0) || (s >= 0 && num(s) > 0);
            if (finished) it.look = "done";
            int sd = list("side", i);                   // two colours: green and orange
            if (sd >= 0 && begun && cell(sd).kind == 'i' && num(sd) >= 0) it.look = num(sd) ? "set" : "done";
            for (int p : {d, w, f, s, lead, sd}) if (p >= 0 && *look(p)) it.look = look(p);
            if (u && cell(u->addr).kind == 'i' && num(u->addr) == i) it.look = "now";
            if (flat) it.sub = Str();                   // the diagram has a table for these
        }
        double below = 7;
        if (flat) {
            static const char* const LISTS[] = {"dist", "parent", "done", "visited", "waiting", "leader", "group", "side", nullptr};
            double x0 = -(n - 1) * STEP / 2;
            below = 4.9;
            bool head = false, kruskal = false;         // Prim and Kruskal use different lists
            for (const Call& c : vm.calls) if (c.parent < 0 && c.from <= vm.at) kruskal = c.label.find("kruskal") == 0;
            for (int k = 0; LISTS[k]; k++) {
                if (list(LISTS[k], 0) < 0 || (global("leader") && kruskal != (Str(LISTS[k]) == "leader"))) continue;
                if (!head) { head = true; title("node", x0 - 0.8, below); for (int i = 0; i < n; i++) pic.add(text("head", i), "small", x0 + i * STEP, below, text(i)).look = "head"; below += 0.66; }
                const Type* t = global(LISTS[k])->type->elem;
                title(LISTS[k], x0 - 0.8, below);
                for (int i = 0; i < n; i++) {
                    int at = list(LISTS[k], i);
                    Str v = !begun || cell(at).kind == 'u' ? Str() : t->kind == K_BOOL ? Str(num(at) ? "yes" : "") : num(at) >= 999 ? Str("\xE2\x88\x9E") : num(at) < 0 && lesson.id == "graphs2" ? Str() : text(num(at));
                    pic.add(text(LISTS[k], ".", i), "small", x0 + i * STEP, below, v).look = look(at);
                }
                below += 0.66;
            }
            below += 1;
        }
        for (const char* name : {"u", "v", "start"}) if (const Var* q = var(name)) if (cell(q->addr).kind == 'i' && num(q->addr) >= 0 && num(q->addr) < n) pic.sign(name, x[num(q->addr)], z[num(q->addr)] + pick(1, 0));
        const Global* order = global("order");
        if (order && directed) {
            int many = 0;                               // the rest of the list is still empty: it would name node 0 again
            HashMap<int, int> was;
            for (int i = 0; i < n; i++) {
                int at = order->addr + i, c = cell(at).kind == 'i' ? num(at) : -1;
                if (c < 0 || c >= n || was.has(c) || num(list("done", c)) <= 0) break;
                was[c] = 1;
                many++;
            }
            for (int i = 0; i < many; i++) {
                int c = num(order->addr + i);
                Item& it = pic.add(text("order", i), "cell", (i - (n - 1) / 2.0) * pick(1.9, STEP), below, !flat && c < lesson.labels.size() ? lesson.labels[c] : text(c));
                it.sub = text(flat ? i : i + 1);
            }
            if (many) title("order", -(n - 1) / 2.0 * pick(1.9, STEP) - pick(1.9, 0.8), below);
            if (many && flat) below += 2;
        }
        otherArrays(-1, below);
    }

    // ---- trees in general: gives every node a place, children under their parent ----
    struct Leaf { Vec<int> kids; double x = 0; int depth = 0; };
    static double spread(Vec<Leaf>& t, int n, int depth, double from, double gap) {     // returns the width that was used
        t[n].depth = depth;
        double w = 0;
        for (int k : t[n].kids) w += spread(t, k, depth + 1, from + w, gap);
        if (t[n].kids.empty()) { t[n].x = from + gap / 2; return gap; }
        t[n].x = (t[t[n].kids[0]].x + t[t[n].kids.back()].x) / 2;
        return w < gap ? gap : w;
    }

    void forest(const Str& array, const Str& size) {
        const Global* p = global(array);
        if (!p) return;
        int n = count(size);
        Vec<Leaf> t;
        t.resize(n);
        for (int i = 0; i < n; i++) { int q = num(p->addr + i); if (q != i && q >= 0 && q < n) t[q].kids.push(i); }
        const double deep = pick(2.4, 1.6);
        double w = 0;
        for (int i = 0; i < n; i++) if (num(p->addr + i) == i) w += spread(t, i, 0, w, pick(1.75, 1.3)) + 0.5;
        for (int i = 0; i < n; i++) {
            int q = num(p->addr + i);
            double x = t[i].x - (w - 0.5) / 2, z = t[i].depth * deep - 1.8;
            if (q != i) pic.join(text("follows", i), x, z, t[q].x - (w - 0.5) / 2, (t[i].depth - 1) * deep - 1.8).look = look(p->addr + i);
            Item& it = pic.add(text("n", i), as(skin.thing, "node"), x, z, text(i));
            if (q == i && !flat) it.sub = "leader";
            it.look = look(p->addr + i, q == i ? "done" : "");
        }
        for (const char* name : {"x", "a", "b"}) if (const Var* v = var(name)) if (cell(v->addr).kind == 'i' && num(v->addr) >= 0 && num(v->addr) < n) pic.sign(name, t[num(v->addr)].x - (w - 0.5) / 2, t[num(v->addr)].depth * deep - pick(0.85, 1.8));
        if (flat) {
            int low = 0;
            for (const Leaf& l : t) if (l.depth > low) low = l.depth;
            double row = low * deep + 0.4, x0 = -(n - 1) * STEP / 2;
            title(array, x0 - 0.8, row);
            for (int i = 0; i < n; i++) { Item& it = pic.add(text("row", i), "cell", x0 + i * STEP, row, text(num(p->addr + i))); it.sub = text(i); it.look = look(p->addr + i); }
        }
    }

    void grid(const Str& array, bool board) {
        const Global* g = global(array);
        if (!g) return;
        int rows = g->type->len, cols = g->type->elem->len;
        const double S = pick(1.12, 1.02);
        double x0 = -(cols - 1) * S / 2, z0 = -(rows - 1) * S / 2;
        for (int r = 0; r < rows; r++) for (int c = 0; c < cols; c++) {
            int at = g->addr + r * cols + c, v = num(at);
            Item& t = pic.add(text("sq", r, ".", c), as("square", "cell"), x0 + c * S, z0 + r * S, board ? Str() : text(v));
            t.look = look(at, board && (r + c) % 2 ? "dark" : "");
            if (board && v == 1) pic.add(text("queen", r), as("queen", "value"), x0 + c * S, z0 + r * S, flat ? "Q" : "").look = look(at);
        }
        if (board) {
            const Var *r = var("row"), *c = var("col");
            if (r && num(r->addr) >= 0 && num(r->addr) < rows) title("row", x0 - pick(1.4, 0.8), z0 + num(r->addr) * S);
            if (c && cell(c->addr).kind == 'i' && num(c->addr) < cols) pic.sign("col", x0 + num(c->addr) * S, z0 + rows * S + pick(0.2, -S));
            return;
        }
        const Var *a = var("a"), *b = var("b");
        if (a && b && a->type->kind == K_STRING && cell(a->addr).kind == 's' && cell(b->addr).kind == 's') {
            Str wa = vm.stringAt(cell(a->addr).i), wb = vm.stringAt(cell(b->addr).i);
            for (int i = 0; i < wa.size() && i + 1 < rows; i++) pic.add(text("a", i), as("tab", "letter"), x0 - 1.25, z0 + (i + 1) * S, wa.sub(i, 1));
            for (int i = 0; i < wb.size() && i + 1 < cols; i++) pic.add(text("b", i), as("tab", "letter"), x0 + (i + 1) * S, z0 - 1.25, wb.sub(i, 1));
        }
    }

    // every call is a student who asks helpers and waits for their answers
    void calls() {
        int op = vm.calls.size() - 1;
        while (op > 0 && vm.calls[op].parent >= 0) op--;                  // the call that you made
        Vec<Leaf> t;
        Vec<int> id;
        HashMap<int, int> at;
        for (int c = op; c >= 0 && c < vm.calls.size(); c++) {
            const Call& q = vm.calls[c];
            if (q.from > vm.at || t.size() >= 64) break;
            Leaf l;
            at[c] = t.size();
            t.push(l);
            id.push(c);
            if (c != op) if (int* p = at.find(q.parent)) t[*p].kids.push(t.size() - 1);
        }
        if (t.empty()) { pic.add("idle", "call", 0, 0, "waiting for work"); return; }
        double w = spread(t, 0, 0, 0, pick(1.9, 2.1));
        int deep = 0;
        for (const Leaf& l : t) if (l.depth > deep) deep = l.depth;
        auto X = [&](int i) { return t[i].x - w / 2; };
        auto Z = [&](int i) { return (t[i].depth - deep / 2.0) * pick(2, 1.5); };
        // on the campus a name keeps its size however far away the camera is, so a crowded row
        // of the same helper shows only what changes: (3, 3) under subsetsFrom(2, 3)
        Vec<int> row;
        for (const Leaf& l : t) { while (row.size() <= l.depth) row.push(0); row[l.depth]++; }
        auto fn = [](const Str& s) { int k = s.find(Str("(")); return k < 0 ? s : s.sub(0, k); };
        for (int i = 0; i < t.size(); i++) {
            const Call& q = vm.calls[id[i]];
            bool finished = q.to >= 0 && q.to <= vm.at;
            Str label = q.label;
            if (const int* up = i ? at.find(q.parent) : nullptr) {
                int p = *up;
                Link& l = pic.join(text("ask", i), X(p), Z(p), X(i), Z(i)); l.arrow = !finished; l.look = finished ? "done" : "";
                Str name = fn(q.label);
                if (!flat && row[t[i].depth] >= 4 && name.size() < q.label.size() && name == fn(vm.calls[id[p]].label)) label = q.label.sub(name.size());
            }
            Item& it = pic.add(text("call", i), "call", X(i), Z(i), label);
            it.sub = finished ? (q.result.empty() ? Str("finished") : text("= ", q.result)) : id[i] == step.call ? Str("working") : Str("waiting");
            it.look = finished ? "done" : id[i] == step.call ? "now" : "";
        }
    }

    // ---- anything that is built with pointers ----
    struct Shape { const Field *next = nullptr, *prev = nullptr, *left = nullptr, *right = nullptr, *kids = nullptr; Vec<const Field*> data; };
    static Shape shapeOf(const StructDef* d) {
        Shape s;
        for (const Field& f : d->fields) {
            const Str& n = names.of(f.name);
            bool self = f.type->kind == K_PTR && f.type->elem->kind == K_STRUCT;
            if (f.type->kind == K_ARRAY && f.type->elem->kind == K_PTR) s.kids = &f;
            else if (!self) { if (f.type->scalar()) s.data.push(&f); }
            else if (n == "left") s.left = &f;
            else if (n == "right") s.right = &f;
            else if (n == "prev" || n == "previous" || n == "back") s.prev = &f;
            else if (!s.next) s.next = &f;
            else if (!s.left) { s.left = s.next; s.right = &f; s.next = nullptr; }
        }
        return s;
    }
    Vec<char> placed, reach;
    Vec<double> bx, bz;
    int target(int addr) const { const Cell& c = cell(addr); return c.kind == 'p' && c.i > 0 ? vm.mem.blockAt(c.i) : -1; }
    const StructDef* defOf(int b) const { const Type* t = vm.mem.blocks[b].elem; return t->kind == K_STRUCT && !vm.mem.blocks[b].array ? t->def : nullptr; }

    void put(int b, double x, double z) {
        if (placed[b]) return;
        placed[b] = 1;
        bx[b] = x; bz[b] = z;
        const Block& k = vm.mem.blocks[b];
        const StructDef* d = defOf(b);
        Shape s = d ? shapeOf(d) : Shape();
        Item& it = pic.add(text("b", b), !d ? "cell" : as(skin.thing, s.left || s.kids ? "node" : s.prev ? "box2" : "box"), x, z);
        bool read = false, wrote = false;
        for (int i = 0; i < k.cells; i++) if (const int* t = touched.find(k.addr + i)) { if (*t == 2) wrote = true; else read = true; }
        it.look = wrote ? "set" : read ? "now" : !reach[b] ? "bad" : "";
        if (!reach[b]) it.sub = "lost";
        if (!d) { it.text = value(k.elem, k.addr); return; }
        if (!s.data.empty()) it.text = value(s.data[0]->type, k.addr + s.data[0]->offset);
        if (it.text == "*" && s.kids) it.text = "start";
        for (int i = 1; i < s.data.size(); i++) {
            Str v = value(s.data[i]->type, k.addr + s.data[i]->offset);
            if (s.data[i]->type->kind == K_BOOL) { if (num(k.addr + s.data[i]->offset)) { it.sub = names.of(s.data[i]->name); if (!*it.look) it.look = "done"; } }
            else if (s.data[i]->type->kind == K_CHAR && lesson.id != "lab") it.sub = v == " " ? Str() : v;
            else if (names.of(s.data[i]->name) == lesson.show || lesson.id == "lab") it.sub = flat && s.left ? text(names.of(s.data[i]->name).sub(0, 1), " = ", v) : text(names.of(s.data[i]->name), " ", v);
        }
    }
    void link(int from, const Field* f, int part = 0) {
        int addr = vm.mem.blocks[from].addr + f->offset + part, to = target(addr);
        if (to < 0 || !placed[to]) return;
        const Str& n = names.of(f->name);
        Link& l = pic.join(text("l", from, ".", f->offset + part), bx[from], bz[from], bx[to], bz[to]);
        l.look = look(addr, reach[from] ? "" : "bad");
        bool back = n == "prev";
        if (flat && back) l.bend = 0.3;
        else if (back) l.bend = 0.5;
        else if (std::fabs(bx[from] - bx[to]) > GAP * 1.9 && std::fabs(bz[from] - bz[to]) < 0.5) l.bend = 1.6;     // goes over others
        else { for (const Field& g : defOf(from)->fields) if (names.of(g.name) == "prev") l.bend = pick(0.5, 0.3); }
    }
    void tree(int root, double& edge, double z0) {
        Vec<Leaf> t;
        Vec<int> id;
        HashMap<int, int> had;
        struct Walk { Painter* p; Vec<Leaf>& t; Vec<int>& id; HashMap<int, int>& had;
            int go(int b) {
                had[b] = 1;
                int me = t.size();
                t.push(Leaf()); id.push(b);
                const StructDef* d = p->defOf(b);
                if (!d) return me;
                Shape s = shapeOf(d);
                int a = p->vm.mem.blocks[b].addr;
                if (s.kids) { for (int i = 0; i < s.kids->type->len; i++) down(me, p->target(a + s.kids->offset + i)); }
                else if (s.left) {
                    int l = p->target(a + s.left->offset), r = p->target(a + s.right->offset);
                    if (l >= 0 || r >= 0) { down(me, l, true); down(me, r, true); }
                }
                return me;
            }
            void down(int me, int b, bool gap = false) {
                if (b >= 0 && !had.has(b) && !p->placed[b]) { int k = go(b); t[me].kids.push(k); }
                else if (gap) { t.push(Leaf()); id.push(-1); t[me].kids.push(t.size() - 1); }       // an empty side keeps its place
            }
        } walk{this, t, id, had};
        walk.go(root);
        bool wide = t.size() > 18;
        double w = spread(t, 0, 0, 0, flat ? (wide ? 1.05 : 1.25) : wide ? 1.15 : 1.5);
        for (int i = 0; i < t.size(); i++) if (id[i] >= 0) put(id[i], edge + t[i].x, z0 + t[i].depth * pick(2.1, 1.5));
        edge += w + 1.2;
    }
    void list(int first, double& z) {
        int b = first, i = 0;
        const int ROW = 7;
        while (b >= 0 && !placed[b]) {
            int row = i / ROW, col = i % ROW;
            if (row % 2) col = ROW - 1 - col;           // the trail turns around at the end of a row
            const StructDef* d = defOf(b);
            Shape s = d ? shapeOf(d) : Shape();
            const double far = flat && s.prev ? 2.7 : 2.15;
            put(b, (col - 3) * far, z + row * pick(2.3, 2) + (flat ? 0 : i % 2 ? 0.42 : -0.2));
            if (!s.next) break;
            int next = vm.mem.blocks[b].addr + s.next->offset;
            if (flat && cell(next).kind == 'p' && cell(next).i == 0 && col != (row % 2 ? 0 : ROW - 1)) {
                double to = bx[b] + (row % 2 ? -1 : 1) * (s.prev ? 2 : 1.75);
                pic.add(text("null", b), "null", to, bz[b], "null").look = look(next);
                pic.join(text("end", b), bx[b], bz[b], to, bz[b]).look = look(next);
            }
            b = target(next);
            i++;
        }
        z += (i > 0 ? (i - 1) / ROW : 0) * 2.3 + 2.6;
    }
    void structure(int b, double& edge, double& z) {
        if (b < 0 || placed[b]) return;
        const StructDef* d = defOf(b);
        Shape s = d ? shapeOf(d) : Shape();
        if (!d) block(b, z);
        else if (s.left || s.kids) tree(b, edge, 0);
        else list(b, z);
    }
    void block(int b, double& z) {                      // new int[5]
        const Block& k = vm.mem.blocks[b];
        placed[b] = 1;
        const double gap = pick(1.3, STEP);
        double x0 = -(k.count - 1) * gap / 2;
        int n = k.count > 16 ? 16 : k.count;
        bx[b] = x0; bz[b] = z;
        for (int i = 0; i < n; i++) {
            Item& it = pic.add(text("b", b, ".", i), "cell", x0 + i * gap, z, k.elem->kind == K_PTR ? Str() : value(k.elem, k.addr + i * k.elem->cells()));
            it.sub = text(i);
            it.look = look(k.addr + i, reach[b] ? "" : "bad");
        }
        z += 2.3;
    }

    void free() {
        const Vec<Block>& all = vm.mem.blocks;
        placed.resize(all.size()); bx.resize(all.size()); bz.resize(all.size());
        reach = vm.reachable();
        while (reach.size() < all.size()) reach.push(1);
        for (int i = 0; i < all.size(); i++) placed[i] = !all[i].live;
        double edge = 0, z = 0;

        // a table of lists: one lane for every bucket
        const Global* table = nullptr;
        for (const Global& g : vm.globals)
            if (g.type->kind == K_ARRAY && g.type->elem->kind == K_PTR && g.type->elem->elem->kind == K_STRUCT && shapeOf(g.type->elem->elem->def).next) table = &g;
        if (table) {
            int len = table->type->len;
            for (int i = 0; flat && i < len; i++) {     // the table stands upright, the chains go to the right
                double y = i * STEP, px = -4;
                Item& t = pic.add(text("lane", i), "slot", -4, y, target(table->addr + i) < 0 ? "/" : "");
                t.sub = text(i);
                t.look = look(table->addr + i);
                for (int b = target(table->addr + i), k = 0; b >= 0 && !placed[b] && k < 6; k++) {
                    put(b, -2 + k * 2.1, y);
                    Link& l = pic.join(text("in", b), px, y, bx[b], y);
                    l.look = !k ? look(table->addr + i) : "";
                    px = bx[b];
                    const StructDef* d = defOf(b);
                    Shape s = d ? shapeOf(d) : Shape();
                    if (!s.next) break;
                    b = target(all[b].addr + s.next->offset);
                }
            }
            if (flat) title(names.of(table->name), -4, -0.95);
            for (int i = 0; !flat && i < len; i++) {
                double x = (i - (len - 1) / 2.0) * 2;
                Item& t = pic.add(text("lane", i), "lane", x, -2.6);
                t.sub = text(i);
                t.look = look(table->addr + i);
                int b = target(table->addr + i), k = 0;
                double bz0 = -2.6, px = x;
                while (b >= 0 && !placed[b] && k < 6) {
                    put(b, x, -0.9 + k * 1.9);
                    Link& l = pic.join(text("in", b), px, bz0, x, -0.9 + k * 1.9);
                    l.look = *look(table->addr + i) && !k ? look(table->addr + i) : "";
                    bz0 = -0.9 + k * 1.9;
                    const StructDef* d = defOf(b);
                    Shape s = d ? shapeOf(d) : Shape();
                    if (!s.next) break;
                    b = target(all[b].addr + s.next->offset);
                    k++;
                }
            }
            if (const Var* v = var("b")) if (cell(v->addr).kind == 'i' && num(v->addr) >= 0 && num(v->addr) < len) { if (flat) pic.sign("b", -4, num(v->addr) * STEP); else pic.sign("b", (num(v->addr) - (len - 1) / 2.0) * 2, -3.6); }
            z = flat ? len * STEP + 1 : 6;
        }
        for (const Global& g : vm.globals) {
            if (g.type->kind == K_PTR) structure(target(g.addr), edge, z);
            else if (!table && g.type->kind == K_ARRAY && g.type->elem->kind == K_PTR) for (int i = 0; i < g.type->len; i++) structure(target(g.addr + i), edge, z);
        }
        if (lesson.id == "lab") {                       // your own code: begin with what nothing else points at, like the head of a list
            Vec<char> inside;
            for (int i = 0; i < all.size(); i++) inside.push(0);
            for (const Block& k : all) if (k.live) for (int i = 0; i < k.cells; i++) { int t = target(k.addr + i); if (t >= 0) inside[t] = 1; }
            for (int pass = 0; pass < 2; pass++) { const Vec<Var>& vars = pass ? outside : here; for (int i = vars.size() - 1; i >= 0; i--) if (vars[i].type->kind == K_PTR) { int t = target(vars[i].addr); if (t >= 0 && !inside[t]) structure(t, edge, z); } }
        }
        for (int pass = 0; pass < 2; pass++) for (const Var& v : pass ? outside : here) if (v.type->kind == K_PTR) structure(target(v.addr), edge, z);
        for (int i = 0; i < all.size(); i++) if (!placed[i]) structure(i, edge, z);
        if (!table) for (int i = 0; i < all.size(); i++) if (all[i].live && placed[i]) if (const StructDef* d = defOf(i))
            for (const Field& f : d->fields) {
                if (f.type->kind == K_PTR) link(i, &f);
                else if (f.type->kind == K_ARRAY && f.type->elem->kind == K_PTR) for (int k = 0; k < f.type->len; k++) link(i, &f, k);
            }
        if (edge > 0) {                                 // put trees in the middle
            double move = (edge - 1.2) / 2;
            for (Item& i : pic.items) i.x -= move;
            for (Link& l : pic.links) { l.ax -= move; l.bx -= move; }
            for (double& x : bx) x -= move;
        }
        // the names of all pointers, next to what they point at
        auto name = [&](const Type* t, int addr, const Str& n) {
            if (t->kind != K_PTR) return;
            int b = target(addr);
            if (b >= 0 && all[b].live) pic.sign(n, bx[b] + (defOf(b) ? 0 : (cell(addr).i - all[b].addr) * pick(1.3, STEP)), bz[b] + pick(0.95, 0));
        };
        for (const Global& g : vm.globals) name(g.type, g.addr, names.of(g.name));
        for (int i = here.size() - 1; i >= 0; i--) name(here[i].type, here[i].addr, names.of(here[i].name));
        if (flat && pic.items.empty()) for (const Global& g : vm.globals) if (g.type->kind == K_PTR && cell(g.addr).kind == 'p') { pic.add("empty", "null", 0, 0, text(names.of(g.name), " = null")); break; }
        double low = 0;
        for (const Item& i : pic.items) if (i.z > low) low = i.z;
        if (lesson.id == "lab") variables(low + (pic.items.empty() ? 0 : 2.6));
        else letters(low + 2.2);
    }
    // the lab has no story of its own, so its plain variables become labelled boxes
    void variables(double z) {
        Vec<Var> plain;
        for (const Global& g : vm.globals) if (g.type->scalar() && g.type->kind != K_PTR) plain.push(Var{g.name, g.type, g.addr});
        for (const Vec<Var>* vars : {&outside, &here}) for (int i = vars->size() - 1; i >= 0; i--) if ((*vars)[i].type->scalar() && (*vars)[i].type->kind != K_PTR) plain.push((*vars)[i]);
        int n = plain.size() > 8 ? 8 : plain.size();
        for (int i = 0; i < n; i++) {
            double x = (i - (n - 1) / 2.0) * pick(2.1, 1.6);
            Item& it = pic.add(text("var", names.of(plain[i].name), plain[i].addr), "cell", x, z, value(plain[i].type, plain[i].addr));
            it.sub = names.of(plain[i].name);
            it.look = look(plain[i].addr);
            // int* a = &x: the sign a stands at x
            for (const Vec<Var>* vars : {&outside, &here}) for (const Var& v : *vars) if (v.type->kind == K_PTR) { const Cell& c = cell(v.addr); if (c.kind == 'p' && c.i == plain[i].addr) pic.sign(names.of(v.name), x, z + 0.95); }
        }
        otherArrays(-1, z + 2.3);
        for (const Global& g : vm.globals) if (g.type->kind == K_ARRAY && g.type->elem->scalar() && g.type->elem->kind != K_PTR) {
            int n = g.type->len > 16 ? 16 : g.type->len;
            for (int i = 0; i < n; i++) { Item& it = pic.add(text("g", names.of(g.name), i), "cell", (i - (n - 1) / 2.0) * 1.3, z + 4.6, value(g.type->elem, g.addr + i)); it.sub = text(i); it.look = look(g.addr + i); }
            pic.sign(names.of(g.name), -(n - 1) * 0.65 - 1.3, z + 4.6);
        }
    }
};

}  // namespace

Picture lessonPicture(const Vm& vm, const Lesson& lesson, bool flat) { return Painter(vm, lesson, flat).paint(); }
