// exercise.cpp - the student's code and the right solution run on the same
// examples, small ones first. If the results differ, the example is made smaller
// as long as the code still fails on it.
#include "exercise.h"

Exercise readExercise(const Str& id, const Str& source) {
    Exercise e;
    e.id = id;
    e.solution = e.starter = source;
    e.lesson = readLesson(id, source);
    Vec<Directive> notes;
    Vec<Token> tok = lex(source, false, &notes, nullptr);
    for (int n = notes.size() - 1; n >= 0; n--) {       // from the end, so that cutting does not move what comes before
        int space = notes[n].text.find(" ");
        Str key = space < 0 ? notes[n].text : notes[n].text.sub(0, space), rest = space < 0 ? Str() : trim(notes[n].text.sub(space + 1));
        if (key == "topic") e.topic = rest;
        else if (key == "hint") e.hint = rest;
        else if (key == "level") e.level = atoi(rest.c());
        else if (key == "tries") e.tries = atoi(rest.c());
        else if (key == "try") e.calls.insertAt(0, rest);
        else if (key == "watch") e.watch = split(rest, ' ');
        else if (key == "letters") e.letters = split(rest, ' ');
        else if (key == "numbers") { e.sorted = rest.find("sorted") >= 0; e.different = rest.find("different") >= 0; }
        else if (key == "make") {
            int s = rest.find(" "), dash = rest.find("-");
            e.make = rest.sub(0, s);
            e.least = atoi(rest.sub(s + 1).c());
            e.most = atoi(rest.sub(dash + 1).c());
        } else if (key == "write") {
            int i = 0;
            while (i < tok.size() && tok[i].line <= notes[n].line) i++;
            int first = i;
            while (i < tok.size() && !(tok[i].kind == T_OP && tok[i].op == OP1('{'))) i++;
            int open = i, deep = 0;
            for (; i < tok.size(); i++) if (tok[i].kind == T_OP) { if (tok[i].op == OP1('{')) deep++; if (tok[i].op == OP1('}') && --deep == 0) break; }
            if (i >= tok.size()) continue;
            Str head = source.sub(tok[first].start, tok[open].start - tok[first].start);
            Str type = head.sub(0, head.find("("));
            Str body = "{\n    // Write your code here.\n";
            if (type.find("void ") < 0) body += type.find("*") >= 0 ? "    return nullptr;\n" : type.find("bool ") >= 0 ? "    return false;\n" : "    return 0;\n";
            e.starter = e.starter.sub(0, tok[open].start) + body + e.starter.sub(tok[i].start);
        }
    }
    return e;
}

namespace {

// what a variable holds, written the way you would draw it
struct Reader {
    const Vm& vm;
    Vec<int> been;
    const Cell& cell(int a) const { return vm.mem.cells[a]; }
    Str data(const Type* t, int at) const {             // the plain fields of a node
        Str s;
        for (const Field& f : t->def->fields) if (f.type->scalar() && f.type->kind != K_PTR) { if (!s.empty()) s += ":"; s += cell(at + f.offset).kind == 'u' ? Str("?") : vm.showPlain(f.type, cell(at + f.offset)); }
        return s;
    }
    Str node(int at) {
        if (at == 0) return "null";
        int b = vm.mem.blockAt(at);
        if (b < 0) return "deleted memory";
        const Type* t = vm.mem.blocks[b].elem;
        if (t->kind != K_STRUCT) return cell(at).kind == 'u' ? Str("?") : vm.showPlain(t, cell(at));
        Str me = data(t, at);
        if (been.indexOf(b) >= 0) return text("back to ", me);
        been.push(b);
        Vec<const Field*> arrows;
        for (const Field& f : t->def->fields) if (f.type->kind == K_PTR && names.of(f.name) != "prev") arrows.push(&f);
        if (arrows.empty()) return me;
        auto to = [&](int i) { const Cell& c = cell(at + arrows[i]->offset); return c.kind == 'p' ? c.i : c.kind == 'u' ? -1 : c.i; };
        if (arrows.size() == 1) return text(me, " \xE2\x86\x92 ", to(0) < 0 ? Str("an arrow that was never set") : node(to(0)));
        if (to(0) == 0 && to(1) == 0) return me;
        Str left = to(0) < 0 ? Str("?") : node(to(0)), right = to(1) < 0 ? Str("?") : node(to(1));
        return text(me, " (", left == "null" ? Str("-") : left, ", ", right == "null" ? Str("-") : right, ")");
    }
    Str of(const Str& what) {
        int colon = what.find(":");
        const Global* g = vm.findGlobal((colon < 0 ? what : what.sub(0, colon)).c());
        if (!g) return Str();
        if (g->type->kind == K_PTR) { been.clear(); return node(cell(g->addr).i); }
        if (g->type->kind != K_ARRAY) return vm.showPlain(g->type, cell(g->addr));
        int n = g->type->len;
        if (colon >= 0) if (const Global* c = vm.findGlobal(what.sub(colon + 1).c())) n = cell(c->addr).i;
        Str s = "[";
        for (int i = 0; i < n && i < g->type->len; i++) { if (i) s += ", "; s += cell(g->addr + i).kind == 'u' ? Str("?") : vm.showPlain(g->type->elem, cell(g->addr + i)); }
        return s + "]";
    }
    Str all(const Vec<Str>& watch) { Str s; for (const Str& w : watch) { if (!s.empty()) s += ",  "; if (watch.size() > 1) s += text(w.sub(0, w.find(":") < 0 ? w.size() : w.find(":")), " = "); s += of(w); } return s; }
};

struct Try { int call = 0, number = 0, place = 0; Str letters; };
struct Example { Vec<int> made; Vec<Try> tries; };

struct Dice { unsigned s; int roll(int n) { s = s * 1103515245u + 12345u; return (int)((s >> 16) & 0x7fff) % n; } };

class Checker {
    const Exercise& e;
    Vm yours, right;
    Dice dice{20261};

    // the example as real calls: addTail(20), removeValue(20)
    Vec<Str> calls(const Example& x) const {
        Vec<Str> out;
        for (int v : x.made) out.push(fill(e.make, v, 0, 0, ""));
        for (const Try& t : x.tries) out.push(fill(e.calls[t.call], t.number, t.place, x.made.size(), t.letters));
        return out;
    }
    static Str fill(const Str& call, int number, int place, int many, const Str& letters) {
        Str s;
        for (int i = 0; i < call.size(); i++) {
            char c = call[i];
            if (c == '?') s += text(number);
            else if (c == '#') s += text(many ? place % many : 0);
            else if (c == '+') s += text(place % (many + 1));
            else if (c == '$') s += text("\"", letters, "\"");
            else s += c;
        }
        return s;
    }

    struct Result { bool ok = false; Problem problem; Str before, after, answer, printed; int from = 0, lost = 0; };
    // runs the whole example; one result for every call that is tested
    Vec<Result> play(Vm& vm, const Vec<Str>& all, int made) {
        Vec<Result> out;
        vm.restart();
        for (int i = 0; i < all.size(); i++) {
            Result r;
            r.before = Reader{vm, {}}.all(e.watch);
            r.from = vm.at;
            int printed = vm.output.size();
            r.ok = vm.run(all[i]);
            vm.seek(vm.steps.size() - 1);
            if (!r.ok) { r.problem = vm.problem; out.push(r); return out; }
            if (i < made) continue;
            r.printed = vm.output.sub(printed);
            int c = vm.calls.size() - 1;
            while (c > 0 && vm.calls[c].parent >= 0) c--;
            r.answer = c >= 0 ? vm.calls[c].result : Str();
            r.after = Reader{vm, {}}.all(e.watch);
            Vec<char> reach = vm.reachable();
            for (int b = 0; b < vm.mem.blocks.size(); b++) if (vm.mem.blocks[b].live && b < reach.size() && !reach[b]) r.lost++;
            out.push(r);
        }
        return out;
    }
    // True when the student's code does something else than the solution. The example ends with the first wrong call.
    bool fails(Example& x, Result* mine = nullptr, Result* good = nullptr) {
        Vec<Str> all = calls(x);
        Vec<Result> a = play(yours, all, x.made.size()), b = play(right, all, x.made.size());
        for (int i = 0; i < a.size(); i++) {
            if (i >= b.size() || !b[i].ok) return false;                    // the example itself makes no sense
            if (a[i].ok && a[i].answer == b[i].answer && a[i].after == b[i].after && a[i].printed == b[i].printed && a[i].lost <= b[i].lost) continue;
            while (x.tries.size() > i + 1) x.tries.pop();
            if (mine) *mine = a[i];
            if (good) *good = b[i];
            return true;
        }
        return false;
    }

    Example make(double size) {
        Example x;
        int n = e.least + (int)(size * (e.most - e.least) + 0.5);
        while (x.made.size() < n) {
            int v = 1 + dice.roll(99);
            if (e.different && x.made.indexOf(v) >= 0) continue;
            int at = x.made.size();
            while (e.sorted && at > 0 && x.made[at - 1] > v) at--;
            x.made.insertAt(at, v);
        }
        int k = e.tries == 1 ? 1 : 1 + (int)(size * (e.tries - 1) + 0.5);
        for (int i = 0; i < k; i++) {
            Try t;
            t.call = dice.roll(e.calls.size());
            t.number = !x.made.empty() && dice.roll(100) < 65 ? x.made[dice.roll(x.made.size())] : 1 + dice.roll(99);
            t.place = dice.roll(50);
            if (!e.letters.empty()) for (int q = (int)(size * 6 + 0.5) + dice.roll(2); q > 0; q--) t.letters += e.letters[dice.roll(e.letters.size())];
            x.tries.push(t);
        }
        return x;
    }
    void shrink(Example& x) {
        for (int round = 0, effort = 0; round < 3; round++) {
            bool smaller = false;
            auto attempt = [&](Example y) { if (++effort > 90 || !fails(y)) return false; x = y; return smaller = true; };
            for (int i = x.made.size() - 1; i >= 0; i--) if (i < x.made.size() && x.made.size() > e.least) { Example y = x; y.made.removeAt(i); attempt(y); }
            for (int i = x.tries.size() - 2; i >= 0; i--) if (i < x.tries.size() - 1) { Example y = x; y.tries.removeAt(i); attempt(y); }
            for (int t = 0; t < x.tries.size(); t++) for (int i = x.tries[t].letters.size() - 1; i >= 0; i--) if (t < x.tries.size() && i < x.tries[t].letters.size()) { Example y = x; y.tries[t].letters = y.tries[t].letters.sub(0, i) + y.tries[t].letters.sub(i + 1); attempt(y); }
            if (!smaller) break;
        }
        // 10, 20, 30 are easier to read than 37, 58, 91
        Vec<int> all = x.made;
        for (const Try& t : x.tries) all.push(t.number);
        Example y = x;
        auto nice = [&](int v) { Vec<int> less; for (int o : all) if (o < v && less.indexOf(o) < 0) less.push(o); return (less.size() + 1) * 10; };
        for (int& v : y.made) v = nice(v);
        for (Try& t : y.tries) t.number = nice(t.number);
        if (fails(y)) x = y;
    }

public:
    Checker(const Exercise& x) : e(x) {}
    Verdict run(const Str& code) {
        Verdict v;
        if (!yours.load(code)) { v.problem = yours.problem; return v; }
        right.load(e.solution);
        const int MANY = 300;
        for (int i = 0; i < MANY; i++) {
            Example x = make(i / (MANY - 1.0));             // the first ones are small
            v.tests++;
            if (!fails(x)) continue;
            shrink(x);
            Result a, b;
            fails(x, &a, &b);                           // once more, so that the student's machine stands at the mistake
            v.calls = calls(x);
            v.before = a.before;
            explain(v, a, b);
            return v;
        }
        v.right = true;
        return v;
    }

private:
    void explain(Verdict& v, const Result& a, const Result& b) {
        const Str& call = v.calls.back();
        Str f = call.sub(0, call.find("("));
        v.step = yours.steps.size() - 1 - a.from;
        v.should = b.after; v.is = a.after;
        if (!a.ok) { v.line = a.problem.line; v.why = text("Line ", v.line, ": ", a.problem.text); v.is = "it stopped with an error"; if (v.should.empty()) v.should = b.answer; return; }
        if (a.answer != b.answer) {
            v.should = b.answer.empty() ? Str("nothing") : b.answer; v.is = a.answer.empty() ? Str("nothing") : a.answer;
            v.why = text("`", call, "` must return ", v.should, ", but yours returns ", v.is, ".");
            return;
        }
        if (a.lost > b.lost) {                          // when was the last arrow to it lost?
            for (int s = a.from; s < yours.steps.size(); s++) {
                yours.seek(s);
                Vec<char> reach = yours.reachable();
                for (int k = 0; k < yours.mem.blocks.size(); k++) if (yours.mem.blocks[k].live && k < reach.size() && !reach[k]) {
                    const Block& q = yours.mem.blocks[k];
                    v.step = s - a.from;
                    v.line = yours.steps[s].line;
                    Str name = q.elem->kind == K_STRUCT ? Reader{yours, {}}.data(q.elem, q.addr) : Str();
                    v.why = v.line ? text("Node ", name, " is lost in line ", v.line, ". Nothing points at it any more, so nobody can use it or delete it.")
                                   : text("Node ", name, " is never deleted. When `", f, "` ends, nothing points at it any more.");
                    return;
                }
            }
        }
        if (a.printed != b.printed && a.after == b.after) { v.should = trim(b.printed); v.is = trim(a.printed); v.why = text("`", call, "` must print something else."); return; }
        v.why = a.before == a.after && b.after != a.after ? text("`", call, "` changes nothing here.") : text("After `", call, "` the result is not right.");
    }
};

}  // namespace

Verdict check(const Exercise& e, const Str& code) { return Checker(e).run(code); }
