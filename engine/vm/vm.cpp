// vm.cpp - runs the syntax tree and records what happened at every step.
#include <cmath>
#include "../ds/queue.h"
#include "vm.h"

Expr* parseCall(Syntax& syn, const Str& code);
Str opText(int op);

static const int MAX_STEPS = 30000, MAX_DEPTH = 600;

static Cell intCell(int i) { Cell c; c.kind = 'i'; c.i = i; return c; }
static Cell ptrCell(int i) { Cell c; c.kind = 'p'; c.i = i; return c; }
static Cell realCell(double d) { Cell c; c.kind = 'd'; c.d = d; return c; }
static Cell strCell(int i) { Cell c; c.kind = 's'; c.i = i; return c; }
static double num(const Cell& c) { return c.kind == 'd' ? c.d : c.i; }

// ---------------------------------------------------------------- setting up
Vm::~Vm() { for (Scope* s : scopes) delete s; delete syn; }

bool Vm::load(const Str& source) {
    delete syn;
    syn = new Syntax();
    problem.clear();
    parse(*syn, source);
    if (syn->problem.any()) { problem = syn->problem; return false; }
    restart();
    return !bad();
}

void Vm::restart() {
    for (Scope* s : scopes) delete s;
    scopes.clear();
    mem.reset();
    steps.clear(); touches.clear(); calls.clear(); globals.clear();
    output.clear();
    problem.clear();
    top = nullptr; frame = nullptr;
    sp = Memory::STACK;
    depth = quiet = touchMark = at = 0;
    globalsEnd = Memory::GLOBALS;
    quiet++;
    for (VarDecl& d : syn->globals) if (!declare(d, true)) break;
    quiet--;
    addStep(0, "");
}

Func* Vm::findFunc(const char* name) const { return syn->findFunc(names.id(name), -1); }
const Global* Vm::findGlobal(int name) const { for (const Global& g : globals) if (g.name == name) return &g; return nullptr; }

void Vm::seek(int step) {
    if (step < 0) step = 0;
    if (step >= steps.size()) step = steps.size() - 1;
    at = step;
    mem.seek(steps[at].changes);
}

void Vm::poke(int addr, int value) { mem.write(addr, intCell(value)); }

void Vm::addStep(int line, const Str& note) {
    if (quiet) return;
    Step s;
    s.line = line;
    s.changes = mem.now;
    s.scope = top;
    s.printed = output.size();
    s.touchFrom = touchMark;
    s.touchTo = touchMark = touches.size();
    s.call = frame ? frame->call : -1;
    s.note = note;
    steps.push(s);
    if (steps.size() > MAX_STEPS)
        fail(line, text("This ran for ", commas(MAX_STEPS), " steps and was stopped. Check the loop around line ", line, ": does it ever end?"));
}

bool Vm::run(const Str& code, bool silent) {
    if (!syn || syn->problem.any()) return false;
    // Running from the middle of the recording starts a new future.
    while (steps.size() > at + 1) steps.pop();
    mem.seek(steps[at].changes);
    mem.forget();
    touches.resize(steps[at].touchTo);
    touchMark = touches.size();
    output = output.sub(0, steps[at].printed);
    while (!calls.empty() && calls.back().from > at) calls.pop();
    problem.clear();
    top = nullptr; frame = nullptr;
    sp = Memory::STACK;
    depth = 0;
    int start = at;

    Expr* e = parseCall(*syn, code);
    if (syn->problem.any()) { problem = syn->problem; syn->problem.clear(); return false; }
    if (silent) quiet++;
    Val v = ev(e);
    if (silent) quiet--;
    if (bad()) {
        Str why = problem.text;
        int line = problem.line;
        if (steps.size() > MAX_STEPS) steps.pop();
        addStep(line, why);
        steps.back().scope = crashTop;
        steps.back().call = crashCall;
        seek(silent ? steps.size() - 1 : start);
        return false;
    }
    Str done = e->kind == E_CALL && e->a->kind == E_NAME ? names.of(e->a->name) : code;
    top = nullptr; frame = nullptr;
    if (v.type && v.type->kind != K_VOID && v.type->scalar() && v.c.kind != 'u' && done != "main")
        addStep(0, text("`", done, "` is finished. The answer is ", show(v.type, v.c), "."));
    else addStep(0, silent ? Str("") : text("`", done, "` is finished."));
    if (silent) { at = steps.size() - 1; } else seek(start);
    return true;
}

void Vm::fail(int line, const Str& why) {
    if (bad()) return;                                  // only the first problem matters
    problem.line = line ? line : 1;
    problem.text = why;
    crashTop = top;
    crashCall = frame ? frame->call : -1;
}

// ---------------------------------------------------------------- showing values
Str Vm::labelOf(const StructDef* d, int addr) const {
    for (const Field& f : d->fields)
        if (f.type->scalar() && f.type->kind != K_PTR) {
            const Cell& c = mem.cells[addr + f.offset];
            return c.kind == 'u' ? Str("?") : showPlain(f.type, c);
        }
    return names.of(d->name);
}
Str Vm::nameOfPlace(int addr) const {
    for (const Global& g : globals)
        if (addr >= g.addr && addr < g.addr + g.type->cells()) {
            if (g.type->kind != K_ARRAY) return names.of(g.name);
            return text(names.of(g.name), "[", (addr - g.addr) / g.type->elem->cells(), "]");
        }
    for (const Scope* s = top ? top : (steps.empty() ? nullptr : steps[at].scope); s; s = s->below)
        if (!s->frame && !s->ref && addr >= s->addr && addr < s->addr + s->type->cells()) {
            if (s->type->kind != K_ARRAY) return names.of(s->name);
            return text(names.of(s->name), "[", (addr - s->addr) / s->type->elem->cells(), "]");
        }
    int b = mem.blockAt(addr);
    if (b >= 0 && mem.blocks[b].array) return text("item ", (addr - mem.blocks[b].addr) / mem.blocks[b].elem->cells());
    return hexAddr(addr);
}
Str Vm::show(const Type* t, const Cell& c) const {
    if (c.kind == 'u') return "?";
    if (c.kind == 'p') {
        if (c.i == 0) return "null";
        if (t->elem && t->elem->kind == K_STRUCT) {
            if (c.i >= Memory::HEAP && mem.blockAt(c.i) < 0) return "freed memory";
            return labelOf(t->elem->def, c.i);
        }
        return nameOfPlace(c.i);
    }
    if (t->kind == K_CHAR) return c.i ? text("'", (char)c.i, "'") : Str("'\\0'");
    if (c.kind == 's') return text("\"", strings.of(c.i), "\"");
    return showPlain(t, c);
}
Str Vm::showPlain(const Type* t, const Cell& c) const {
    switch (t->kind) {
        case K_CHAR: return Str(text((char)c.i));
        case K_BOOL: return c.i ? "true" : "false";
        case K_DOUBLE: return text(num(c));
        case K_STRING: return strings.of(c.i);
        case K_PTR: case K_NULL: return c.i ? hexAddr(c.i) : Str("0");
        default: return c.kind == 'd' ? text(c.d) : text(c.i);
    }
}
Str Vm::becomes(const Type* t, const Cell& c) const {
    if (c.kind == 'p') return c.i == 0 ? Str("becomes null") : text("now points to ", show(t, c));
    return text("becomes ", show(t, c));
}

// Writes the condition again with the values put in: key < node->key  ->  25 < 40
Str Vm::explain(const Expr* e) const {
    bool fresh = e->seen > since;
    switch (e->kind) {
        case E_BINARY: {
            bool logic = e->op == OP2('&', '&') || e->op == OP2('|', '|');
            if (logic && !(e->b->seen > since)) return explain(e->a);                  // the rest was never looked at
            return text(explain(e->a), " ", opText(e->op), " ", explain(e->b));
        }
        case E_UNARY:
            if (e->op == '!') return text("not ", explain(e->a));
            if (e->op == '-') return text("-", explain(e->a));
            return fresh ? e->shown : src(e);
        case E_NAME: case E_MEMBER: case E_INDEX: case E_CALL: case E_POSTFIX: case E_CHOOSE: case E_CAST: return fresh ? e->shown : src(e);
        default: return src(e);
    }
}
Str Vm::placeText(const Expr* e) const {
    if (e->kind == E_INDEX && e->b->seen > since) return text(placeText(e->a), "[", e->b->shown, "]");
    return src(e);
}
Vm::Val Vm::keep(Expr* e, const Val& v) {
    if (!quiet && !bad() && v.type) {
        e->seen = ++clock;
        e->shown = v.type->scalar() ? show(v.type, v.c) : src(e);
    }
    return v;
}

// ---------------------------------------------------------------- variables and memory
const Scope* Vm::pushVar(int name, Type* t, int addr, bool ref) {
    Scope* s = new Scope{top, false, name, t, addr, ref, Str(), frame ? frame->call : -1};
    scopes.push(s);
    return top = s;
}
int Vm::grab(int cells, int line) {
    if (sp + cells >= Memory::HEAP) { fail(line, "The stack is full. That is a stack overflow: too many calls, or an array too big for the stack."); return Memory::STACK; }
    int at0 = sp;
    sp += cells;
    return at0;
}
const Scope* Vm::findVar(int name) const {
    for (const Scope* s = top; s && !s->frame; s = s->below) if (s->name == name) return s;
    return nullptr;
}
void Vm::destroy(Type* t, int addr, int line) {
    if (t->kind != K_STRUCT) return;
    if (Func* d = t->def->dtor()) { Vec<Expr*> none; callFunc(d, none, addr, line); }
    for (const Field& f : t->def->fields) if (f.type->kind == K_STRUCT) destroy(f.type, addr + f.offset, line);
}
// Leaves a block: objects die in the reverse order they were made.
void Vm::leave(const Scope* saved, int savedSp) {
    while (top != saved) {
        const Scope* s = top;
        if (!bad() && !s->frame && !s->ref && s->type->kind == K_STRUCT) destroy(s->type, s->addr, 0);
        top = s->below;
    }
    sp = savedSp;
}
bool Vm::checkPlace(int addr, int line, const char* doing) {
    if (addr < Memory::GLOBALS) { fail(line, text("This ", doing, "s through a null pointer.")); return false; }
    if (addr >= Memory::HEAP && mem.blockAt(addr) < 0) {
        fail(line, text("This ", doing, "s memory that was already deleted (a dangling pointer)."));
        return false;
    }
    return true;
}
Vm::Val Vm::load(const Val& place, Expr* e) {
    if (bad() || !place.type) return Val();
    if (!place.type->scalar()) return place;
    if (!checkPlace(place.addr, e->line, "read")) return Val();
    const Cell& c = mem.cells[place.addr];
    if (c.kind == 'u') { fail(e->line, text(src(e), " is used before it was given a value. Its memory holds garbage.")); return Val(); }
    if (!quiet) touches.push(Touch{place.addr, false});
    Val v;
    v.type = place.type; v.c = c; v.addr = place.addr;
    return v;
}
bool Vm::convert(Val& v, Type* to, int line) {
    if (bad() || !v.type) return false;
    if (v.type == to) return true;
    if (to->number() && v.type->number()) {
        if (to->kind == K_DOUBLE) v.c = realCell(num(v.c));
        else if (to->kind == K_BOOL) v.c = intCell(num(v.c) != 0);
        else if (to->kind == K_CHAR) v.c = intCell((int)num(v.c) & 255);
        else v.c = intCell((int)num(v.c));
        v.type = to;
        return true;
    }
    if (to->kind == K_PTR) {
        if (v.type->kind == K_NULL || (v.type->kind == K_INT && v.addr < 0 && v.c.i == 0)) { v.type = to; v.c = ptrCell(0); return true; }
        if (v.type->kind == K_ARRAY && v.type->elem == to->elem) { v.type = to; v.c = ptrCell(v.addr); return true; }
        if (v.type->kind == K_PTR && (to->elem->kind == K_VOID || v.type->elem->kind == K_VOID)) { v.type = to; return true; }
        if (v.type->kind == K_STRING) { fail(line, "Use string instead of char* for text."); return false; }
    }
    if (to->kind == K_BOOL && v.type->kind == K_PTR) { v.c = intCell(v.c.i != 0); v.type = to; return true; }
    Str hint;
    if (v.type->kind == K_PTR && v.type->elem == to) hint = " Did you forget the * to follow the pointer?";
    if (to->kind == K_PTR && to->elem == v.type) hint = " Did you forget the & to take its address?";
    fail(line, text("A ", typeName(v.type), " cannot be used as a ", typeName(to), ".", hint));
    return false;
}
void Vm::store(const Val& place, Val v, int line) {
    if (bad() || !place.type || !checkPlace(place.addr, line, "write")) return;
    if (!convert(v, place.type, line)) return;
    if (place.type->kind == K_STRUCT) {
        int n = place.type->cells();
        for (int i = 0; i < n; i++) mem.write(place.addr + i, mem.cells[v.addr + i]);
    } else if (place.type->kind == K_ARRAY) { fail(line, "A whole array cannot be copied with =. Copy it item by item."); return; }
    else mem.write(place.addr, v.c);
    if (!quiet) touches.push(Touch{place.addr, true});
}
void Vm::zero(Type* t, int addr) {
    if (t->kind == K_ARRAY) { for (int i = 0; i < t->len; i++) zero(t->elem, addr + i * t->elem->cells()); return; }
    if (t->kind == K_STRUCT) { for (const Field& f : t->def->fields) zero(f.type, addr + f.offset); return; }
    mem.write(addr, t->kind == K_PTR ? ptrCell(0) : t->kind == K_DOUBLE ? realCell(0) : t->kind == K_STRING ? strCell(strings.id("")) : intCell(0));
}
void Vm::fillList(Type* t, int addr, Expr* list) {
    if (list->kind != E_LIST) { Val place; place.type = t; place.addr = addr; store(place, ev(list), list->line); return; }
    if (t->kind == K_ARRAY) {
        if (list->args.size() > t->len) { fail(list->line, text("There are ", list->args.size(), " values but only ", t->len, " places.")); return; }
        for (int i = 0; i < t->len && !bad(); i++) {
            int a = addr + i * t->elem->cells();
            if (i < list->args.size()) fillList(t->elem, a, list->args[i]); else zero(t->elem, a);
        }
    } else if (t->kind == K_STRUCT) construct(t, addr, list->args, true, list->line);
    else if (list->args.size() == 1) fillList(t, addr, list->args[0]);
    else if (list->args.empty()) zero(t, addr);
    else fail(list->line, text("One ", typeName(t), " cannot hold ", list->args.size(), " values."));
}
// Builds an object at addr. `given` is true when ( ) or { } was written.
int Vm::construct(Type* t, int addr, Vec<Expr*>& args, bool given, int line) {
    if (t->kind == K_ARRAY) {
        Vec<Expr*> none;
        for (int i = 0; i < t->len && !bad(); i++) construct(t->elem, addr + i * t->elem->cells(), none, given, line);
        return addr;
    }
    if (t->kind != K_STRUCT) {
        Val place; place.type = t; place.addr = addr;
        if (args.size() > 1) fail(line, text("One ", typeName(t), " takes one value."));
        else if (args.size() == 1) { Val v = ev(args[0]); if (convert(v, t, line)) mem.write(addr, v.c); }
        else if (given) zero(t, addr);
        else mem.write(addr, Cell());
        return addr;
    }
    StructDef* d = t->def;
    Func* make = d->ctor(args.size());
    if (d->hasCtor() && !make) { fail(line, text(names.of(d->name), " has no constructor that takes ", args.size(), args.size() == 1 ? " value." : " values.")); return addr; }
    if (given && !make) zero(t, addr);
    for (const Field& f : d->fields) {
        Vec<Expr*> none;
        if (f.init) fillList(f.type, addr + f.offset, f.init);
        else if (f.type->kind == K_STRUCT || (f.type->kind == K_ARRAY && f.type->elem->kind == K_STRUCT)) construct(f.type, addr + f.offset, none, false, line);
        else if (!given || make) for (int i = 0; i < f.type->cells(); i++) mem.write(addr + f.offset + i, Cell());
    }
    if (make) { callFunc(make, args, addr, line); return addr; }
    if (args.size() > d->fields.size()) { fail(line, text(names.of(d->name), " has only ", d->fields.size(), " fields.")); return addr; }
    for (int i = 0; i < args.size() && !bad(); i++) fillList(d->fields[i].type, addr + d->fields[i].offset, args[i]);
    return addr;
}
bool Vm::declare(VarDecl& d, bool global) {
    if (d.ref) {
        Val place = lv(d.init);
        if (!bad()) { if (global) globals.push(Global{d.name, place.type, place.addr}); else pushVar(d.name, place.type, place.addr, true); }
        return !bad();
    }
    Val v;
    Type* t = d.type;
    bool simple = d.init && d.init->kind != E_LIST;
    if (simple && (!t || t->scalar())) {
        v = ev(d.init);
        if (bad()) return false;
        if (!t) { if (v.type->kind == K_ARRAY) convert(v, syn->ptr(v.type->elem), d.line); t = v.type; }
        if (!convert(v, t, d.line)) return false;
    }
    int addr;
    if (global) {
        addr = globalsEnd;
        globalsEnd += t->cells();
        if (globalsEnd > Memory::STACK) { fail(d.line, "The global variables need more memory than there is here."); return false; }
        globals.push(Global{d.name, t, addr});
    } else addr = grab(t->cells(), d.line);
    if (bad()) return false;

    if (simple && t->scalar()) { mem.write(addr, v.c); if (!quiet) touches.push(Touch{addr, true}); }
    else if (simple && t->kind == K_ARRAY && d.init->kind == E_STRING) {                    // char s[] = "abc"
        for (int i = 0; i < t->len; i++) mem.write(addr + i, intCell(i < d.init->str.size() ? d.init->str[i] : 0));
    } else if (d.init) fillList(t, addr, d.init);
    else if (global && !d.hasArgs && !(t->kind == K_STRUCT && t->def->hasCtor())) {
        zero(t, addr);                                                                      // globals start at zero
        Vec<Expr*> none;
        if (t->kind == K_STRUCT) construct(t, addr, none, true, d.line);
    } else construct(t, addr, d.args, d.hasArgs, d.line);
    if (!global && !bad()) pushVar(d.name, t, addr, false);
    return !bad();
}

// ---------------------------------------------------------------- places (things with an address)
int Vm::offsetPtr(const Val& p, int n, Expr* e) {
    int size = p.type->elem->cells(), to = p.c.i + n * size;
    if (p.c.i == 0) { fail(e->line, text(src(e->kind == E_INDEX ? e->a : e), " is null, so there is nothing to index.")); return 0; }
    if (p.c.i >= Memory::HEAP) {
        int b = mem.blockAt(p.c.i);
        if (b < 0) { fail(e->line, text(src(e), " uses memory that was already deleted (a dangling pointer).")); return 0; }
        const Block& k = mem.blocks[b];
        if (e->kind == E_INDEX && (to < k.addr || to >= k.addr + k.cells)) {
            fail(e->line, text(src(e), " is outside the array. Its places are 0 to ", k.count - 1, ", and this asks for ", n, "."));
            return 0;
        }
    } else if (e->kind == E_INDEX) {
        auto outside = [&](int addr, const Type* t) { return p.c.i >= addr && p.c.i < addr + t->cells() && (to < addr || to >= addr + t->cells()); };
        bool out = false;
        for (const Global& g : globals) out = out || outside(g.addr, g.type);
        for (const Scope* s = top; s; s = s->below) if (!s->frame && !s->ref) out = out || outside(s->addr, s->type);
        if (out) { fail(e->line, text(src(e), " is outside the array: place ", n, " does not exist.")); return 0; }
    }
    return to;
}
Vm::Val Vm::lv(Expr* e) {
    Val r;
    if (bad()) return r;
    switch (e->kind) {
        case E_NAME: {
            if (const Scope* s = findVar(e->name)) { r.type = s->type; r.addr = s->addr; return r; }
            if (frame && frame->selfDef)
                if (const Field* f = frame->selfDef->field(e->name)) { r.type = f->type; r.addr = frame->self + f->offset; return r; }
            if (const Global* g = findGlobal(e->name)) { r.type = g->type; r.addr = g->addr; return r; }
            fail(e->line, text("There is no variable called ", names.of(e->name), " here."));
            return r;
        }
        case E_MEMBER: {
            Val o = e->op ? ev(e->a) : (e->a->kind == E_CALL || e->a->kind == E_MAKE ? ev(e->a) : lv(e->a));
            if (bad()) return r;
            if (e->op) {
                if (o.type->kind == K_STRUCT) { fail(e->line, text(src(e->a), " is the object itself, not a pointer. Use a dot: ", src(e->a), ".", names.of(e->name))); return r; }
                if (o.type->kind != K_PTR || o.type->elem->kind != K_STRUCT) { fail(e->line, text("-> needs a pointer to a struct, but ", src(e->a), " is a ", typeName(o.type), ".")); return r; }
                if (o.c.i == 0) { fail(e->line, text(src(e->a), " is null, so ", src(e), " does not exist. On a real computer this is a segmentation fault.")); return r; }
                if (o.c.i >= Memory::HEAP && mem.blockAt(o.c.i) < 0) { fail(e->line, text(src(e->a), " points to memory that was already deleted (a dangling pointer).")); return r; }
                o.addr = o.c.i;
                o.type = o.type->elem;
            } else if (o.type->kind == K_PTR) { fail(e->line, text(src(e->a), " is a pointer. Use an arrow: ", src(e->a), "->", names.of(e->name))); return r; }
            if (o.type->kind != K_STRUCT) { fail(e->line, text("A ", typeName(o.type), " has no parts called ", names.of(e->name), ".")); return r; }
            const Field* f = o.type->def->field(e->name);
            if (!f) {
                Vec<Str> options;
                for (const Field& g : o.type->def->fields) options.push(names.of(g.name));
                Str near = closestName(names.of(e->name), options);
                fail(e->line, text(typeName(o.type), " has no field called ", names.of(e->name), near.empty() ? Str(".") : text(". Did you mean ", near, "?")));
                return r;
            }
            r.type = f->type; r.addr = o.addr + f->offset;
            return r;
        }
        case E_INDEX: {
            Val base = ev(e->a), i = ev(e->b);
            if (bad()) return r;
            if (!i.type->number() || i.type->kind == K_DOUBLE) { fail(e->line, "An index must be a whole number."); return r; }
            if (base.type->kind == K_ARRAY) {
                if (i.c.i < 0 || i.c.i >= base.type->len) {
                    fail(e->line, text(src(e), " is outside the array. Its places are 0 to ", base.type->len - 1, ", and this asks for ", i.c.i, "."));
                    return r;
                }
                r.type = base.type->elem;
                r.addr = base.addr + i.c.i * r.type->cells();
                return r;
            }
            if (base.type->kind != K_PTR) { fail(e->line, text(src(e->a), " is a ", typeName(base.type), ", so it cannot be indexed with [ ].")); return r; }
            r.type = base.type->elem;
            r.addr = offsetPtr(base, i.c.i, e);
            return r;
        }
        case E_UNARY:
            if (e->op == '*') {
                Val p = ev(e->a);
                if (bad()) return r;
                if (p.type->kind == K_ARRAY) convert(p, syn->ptr(p.type->elem), e->line);
                if (p.type->kind != K_PTR) { fail(e->line, text("* needs a pointer, but ", src(e->a), " is a ", typeName(p.type), ".")); return r; }
                if (p.c.i == 0) { fail(e->line, text(src(e->a), " is null, so there is nothing at the end of it.")); return r; }
                r.type = p.type->elem; r.addr = p.c.i;
                checkPlace(r.addr, e->line, "read");
                return r;
            }
            if (e->op == OP2('+', '+') || e->op == OP2('-', '-')) { ev(e); return lv(e->a); }
            break;
        case E_ASSIGN: ev(e); return lv(e->a);
        case E_CALL: case E_MAKE: case E_CHOOSE: r = ev(e); if (!bad() && r.addr < 0) fail(e->line, "This value has no place in memory."); return r;
        default: break;
    }
    fail(e->line, text(src(e), " is a value, not a place that can be changed."));
    return r;
}

// ---------------------------------------------------------------- values
bool Vm::truth(const Val& v, Expr* e) {
    if (bad()) return false;
    if (v.type->number()) return num(v.c) != 0;
    if (v.type->kind == K_PTR || v.type->kind == K_NULL) return v.c.i != 0;
    fail(e->line, text("A ", typeName(v.type), " is neither true nor false."));
    return false;
}
Vm::Val Vm::arith(int op, Val x, Val y, Expr* e) {
    Val r;
    if (bad()) return r;
    auto give = [&](Type* t, Cell c) { r.type = t; r.c = c; return r; };
    if (x.type->kind == K_ARRAY) convert(x, syn->ptr(x.type->elem), e->line);
    if (y.type->kind == K_ARRAY) convert(y, syn->ptr(y.type->elem), e->line);
    Kind a = x.type->kind, b = y.type->kind;
    bool pa = a == K_PTR || a == K_NULL, pb = b == K_PTR || b == K_NULL;

    if (a == K_STRING || b == K_STRING) {
        auto str = [&](const Val& v) { return v.type->kind == K_STRING ? strings.of(v.c.i) : v.type->kind == K_CHAR ? text((char)v.c.i) : Str(); };
        bool ok = (a == K_STRING || a == K_CHAR) && (b == K_STRING || b == K_CHAR);
        if (ok && op == '+') return give(syn->tString, strCell(strings.id(str(x) + str(y))));
        if (ok && a == b) {
            int c = strcmp(strings.of(x.c.i).c(), strings.of(y.c.i).c());
            switch (op) {
                case OP2('=', '='): return give(syn->tBool, intCell(c == 0));
                case OP2('!', '='): return give(syn->tBool, intCell(c != 0));
                case '<': return give(syn->tBool, intCell(c < 0));
                case '>': return give(syn->tBool, intCell(c > 0));
                case OP2('<', '='): return give(syn->tBool, intCell(c <= 0));
                case OP2('>', '='): return give(syn->tBool, intCell(c >= 0));
            }
        }
    } else if (pa || pb) {
        if (pa && !pb && (op == '+' || op == '-') && a == K_PTR) { Val p = x; int to = offsetPtr(p, op == '+' ? y.c.i : -y.c.i, e); return give(x.type, ptrCell(to)); }
        if (pa && pb && op == '-' && a == K_PTR && x.type == y.type) return give(syn->tInt, intCell((x.c.i - y.c.i) / x.type->elem->cells()));
        bool zeroOk = (pa || (a == K_INT && x.c.i == 0)) && (pb || (b == K_INT && y.c.i == 0));
        if (zeroOk) switch (op) {
            case OP2('=', '='): return give(syn->tBool, intCell(x.c.i == y.c.i));
            case OP2('!', '='): return give(syn->tBool, intCell(x.c.i != y.c.i));
            case '<': return give(syn->tBool, intCell(x.c.i < y.c.i));
            case '>': return give(syn->tBool, intCell(x.c.i > y.c.i));
            case OP2('<', '='): return give(syn->tBool, intCell(x.c.i <= y.c.i));
            case OP2('>', '='): return give(syn->tBool, intCell(x.c.i >= y.c.i));
        }
    } else if (x.type->number() && y.type->number()) {
        bool real = a == K_DOUBLE || b == K_DOUBLE;
        double p = num(x.c), q = num(y.c);
        unsigned i = (unsigned)x.c.i, j = (unsigned)y.c.i;                  // unsigned wraps around safely
        switch (op) {
            case '+': return real ? give(syn->tDouble, realCell(p + q)) : give(syn->tInt, intCell((int)(i + j)));
            case '-': return real ? give(syn->tDouble, realCell(p - q)) : give(syn->tInt, intCell((int)(i - j)));
            case '*': return real ? give(syn->tDouble, realCell(p * q)) : give(syn->tInt, intCell((int)(i * j)));
            case '/':
                if (q == 0) { fail(e->line, text("This divides by zero: ", src(e->b ? e->b : e), " is 0.")); return r; }
                return real ? give(syn->tDouble, realCell(p / q)) : give(syn->tInt, intCell((int)((long long)x.c.i / y.c.i)));
            case '%':
                if (real) { fail(e->line, "% only works on whole numbers."); return r; }
                if (y.c.i == 0) { fail(e->line, text("This takes a remainder by zero: ", src(e->b ? e->b : e), " is 0.")); return r; }
                return give(syn->tInt, intCell((int)((long long)x.c.i % y.c.i)));
            case OP2('=', '='): return give(syn->tBool, intCell(p == q));
            case OP2('!', '='): return give(syn->tBool, intCell(p != q));
            case '<': return give(syn->tBool, intCell(p < q));
            case '>': return give(syn->tBool, intCell(p > q));
            case OP2('<', '='): return give(syn->tBool, intCell(p <= q));
            case OP2('>', '='): return give(syn->tBool, intCell(p >= q));
            case '&': if (!real) return give(syn->tInt, intCell(x.c.i & y.c.i)); break;
            case '|': if (!real) return give(syn->tInt, intCell(x.c.i | y.c.i)); break;
            case '^': if (!real) return give(syn->tInt, intCell(x.c.i ^ y.c.i)); break;
            case OP2('<', '<'): if (!real) return give(syn->tInt, intCell((int)(i << (j & 31)))); break;
            case OP2('>', '>'): if (!real) return give(syn->tInt, intCell(x.c.i >> (j & 31))); break;
        }
    }
    fail(e->line, text(opText(op), " does not work between a ", typeName(x.type), " and a ", typeName(y.type), "."));
    return r;
}
void Vm::print(Expr* e) {                                                   // cout << a << b << endl
    if (bad() || e->kind == E_NAME) return;
    print(e->a);
    if (bad()) return;
    if (e->b->kind == E_NAME && names.of(e->b->name) == "endl") { output += '\n'; return; }
    Val v = ev(e->b);
    if (bad()) return;
    if (v.type->kind == K_ARRAY && v.type->elem->kind == K_CHAR) {
        for (int i = 0; i < v.type->len && mem.cells[v.addr + i].i; i++) output += (char)mem.cells[v.addr + i].i;
    } else if (v.type->kind == K_ARRAY) output += hexAddr(v.addr);
    else if (v.type->kind == K_BOOL) output += v.c.i ? "1" : "0";
    else if (v.type->scalar()) output += showPlain(v.type, v.c);
    else fail(e->line, text("cout does not know how to print a whole ", typeName(v.type), ". Print its fields."));
}
static bool isCout(const Expr* e) {
    while (e->kind == E_BINARY && e->op == OP2('<', '<')) e = e->a;
    return e->kind == E_NAME && (names.of(e->name) == "cout" || names.of(e->name) == "cerr");
}
Vm::Val Vm::evBinary(Expr* e) {
    Val r;
    if (e->op == OP2('<', '<') && isCout(e)) { print(e); r.type = syn->tVoid; return r; }
    if (e->op == OP2('&', '&') || e->op == OP2('|', '|')) {
        bool x = truth(ev(e->a), e->a);
        if (bad()) return r;
        bool stop = e->op == OP2('&', '&') ? !x : x;                        // the answer is already known
        bool y = stop ? x : truth(ev(e->b), e->b);
        r.type = syn->tBool;
        r.c = intCell(y);
        return r;
    }
    Val x = ev(e->a);
    Val y = bad() ? Val() : ev(e->b);
    return arith(e->op, x, y, e);
}
Vm::Val Vm::evNative(Expr* e, const Str& n, bool& handled) {
    Val r;
    handled = true;
    int argc = e->args.size();
    if (n == "swap" && argc == 2) {
        Val a = lv(e->args[0]), b = lv(e->args[1]);
        Val x = load(a, e->args[0]), y = load(b, e->args[1]);
        store(a, y, e->line);
        store(b, x, e->line);
        r.type = syn->tVoid;
        return r;
    }
    if ((n == "max" || n == "min") && argc == 2) {
        Val a = ev(e->args[0]), b = ev(e->args[1]);
        if (bad()) return r;
        Val less = arith('<', a, b, e);
        if (bad()) return r;
        return (n == "max") == (less.c.i != 0) ? b : a;
    }
    if (n == "rand" && argc == 0) { static unsigned seed = 12345; seed = seed * 1103515245u + 12345u; r.type = syn->tInt; r.c = intCell((int)(seed >> 16 & 32767)); return r; }
    if ((n == "abs" || n == "sqrt" || n == "floor") && argc == 1) {
        Val a = ev(e->args[0]);
        if (bad() || !a.type->number()) { fail(e->line, text(n, " needs a number.")); return r; }
        if (n == "abs" && a.type->kind != K_DOUBLE) { r.type = syn->tInt; r.c = intCell(a.c.i < 0 ? -a.c.i : a.c.i); return r; }
        r.type = syn->tDouble;
        r.c = realCell(n == "abs" ? fabs(a.c.d) : n == "sqrt" ? sqrt(num(a.c)) : floor(num(a.c)));
        return r;
    }
    if (n == "pow" && argc == 2) {
        Val a = ev(e->args[0]), b = ev(e->args[1]);
        if (!bad()) { r.type = syn->tDouble; r.c = realCell(pow(num(a.c), num(b.c))); }
        return r;
    }
    handled = false;
    return r;
}
Vm::Val Vm::evStringMethod(Expr* e, const Val& s) {
    Val r;
    const Str& n = names.of(e->a->name);
    Str v = strings.of(s.c.i);
    if ((n == "length" || n == "size") && e->args.empty()) { r.type = syn->tInt; r.c = intCell(v.size()); return r; }
    if (n == "empty" && e->args.empty()) { r.type = syn->tBool; r.c = intCell(v.empty()); return r; }
    if (n == "substr" && e->args.size() >= 1) {
        Val a = ev(e->args[0]), b;
        if (e->args.size() > 1) b = ev(e->args[1]);
        if (!bad()) { r.type = syn->tString; r.c = strCell(strings.id(e->args.size() > 1 ? v.sub(a.c.i, b.c.i) : v.sub(a.c.i))); }
        return r;
    }
    fail(e->line, text("string has no method called ", n, " here. You can use length, empty and substr."));
    return r;
}
Vm::Val Vm::evCall(Expr* e) {
    Val r;
    Expr* f = e->a;
    if (f->kind == E_MEMBER) {
        Val o = f->op ? ev(f->a) : (f->a->kind == E_CALL || f->a->kind == E_STRING ? ev(f->a) : lv(f->a));
        if (bad()) return r;
        if (!f->op && o.type->kind == K_STRING) return evStringMethod(e, load(o, f->a));
        int self = o.addr;
        Type* t = o.type;
        if (f->op) {
            if (t->kind != K_PTR) { fail(e->line, text(src(f->a), " is not a pointer, so use a dot: ", src(f->a), ".", names.of(f->name), "()")); return r; }
            if (o.c.i == 0) { fail(e->line, text(src(f->a), " is null, so ", names.of(f->name), "() has nothing to work on.")); return r; }
            self = o.c.i;
            t = t->elem;
        } else if (t->kind == K_PTR) { fail(e->line, text(src(f->a), " is a pointer, so use an arrow: ", src(f->a), "->", names.of(f->name), "()")); return r; }
        if (t->kind != K_STRUCT) { fail(e->line, text("A ", typeName(t), " has no methods.")); return r; }
        Func* m = t->def->method(f->name, e->args.size());
        if (!m) { fail(e->line, text(typeName(t), " has no method called ", names.of(f->name), ".")); return r; }
        return callFunc(m, e->args, self, e->line);
    }
    if (f->kind != E_NAME) { fail(e->line, "Only functions can be called with ( )."); return r; }
    if (frame && frame->selfDef) if (Func* m = frame->selfDef->method(f->name, e->args.size())) return callFunc(m, e->args, frame->self, e->line);
    if (Func* g = syn->findFunc(f->name, e->args.size())) return callFunc(g, e->args, -1, e->line);
    bool handled;
    r = evNative(e, names.of(f->name), handled);
    if (!handled) fail(e->line, text("There is no function called ", names.of(f->name), " that takes ", e->args.size(), " values."));
    return r;
}
Vm::Val Vm::callFunc(Func* f, Vec<Expr*>& args, int self, int line) {
    Val r;
    if (bad()) return r;
    if (!f->body) { fail(line, text(names.of(f->name), " has no body.")); return r; }
    if (f->params.size() != args.size()) { fail(line, text(names.of(f->name), " takes ", f->params.size(), " values, not ", args.size(), ".")); return r; }
    Vec<Val> given;
    for (int i = 0; i < args.size(); i++) {                                 // arguments belong to the caller
        const Param& p = f->params[i];
        if (p.ref && (args[i]->kind == E_NAME || args[i]->kind == E_MEMBER || args[i]->kind == E_INDEX || args[i]->kind == E_UNARY)) given.push(lv(args[i]));
        else { Val v = ev(args[i]); if (!bad()) convert(v, p.type, line); given.push(v); if (p.ref) given.back().addr = -1; }
        if (bad()) return r;
    }
    if (++depth > MAX_DEPTH) {
        fail(line, text(names.of(f->name), " has called itself ", MAX_DEPTH, " times. It probably never reaches its base case. This is a stack overflow."));
        return r;
    }
    const Scope* savedTop = top;
    Frame* savedFrame = frame;
    int savedSp = sp;
    Frame mine;
    mine.fn = f;
    mine.self = self;
    mine.selfDef = f->owner;
    const Str* hush = f->owner ? nullptr : hushed.find(f->name);       // preparation work: show only the result
    bool silent = f->ctor || f->dtor || hush;
    if (silent) quiet++;

    Str title = text(names.of(f->name), "("), with;
    for (int i = 0; i < args.size() && !quiet; i++) {
        const Param& p = f->params[i];
        if (p.type->kind == K_STRUCT) { title += text(i ? ", " : "", names.of(p.name)); continue; }
        bool items = p.type->kind == K_PTR && p.type->elem->kind != K_STRUCT;
        Cell c = p.ref && given[i].addr >= 0 ? mem.cells[given[i].addr] : given[i].c;
        Str v = show(p.type, c);
        title += text(i ? ", " : "", items ? names.of(p.name) : v);
        if (p.name >= 0 && !items) with += text(with.empty() ? " with " : ", ", names.of(p.name), " = ", v);
    }
    title += ")";
    if (!quiet) {
        calls.push(Call{savedFrame ? savedFrame->call : -1, title, Str(), steps.size(), steps.size(), depth});
        mine.call = calls.size() - 1;
    }
    Scope* mark = new Scope{top, true, f->name, nullptr, 0, false, title, mine.call};
    scopes.push(mark);
    top = mark;
    frame = &mine;
    if (self >= 0 && !silent) {
        int a = grab(1, line);
        mem.write(a, ptrCell(self));
        pushVar(names.id("this"), syn->ptr(syn->make(K_STRUCT, nullptr, 0, f->owner)), a, false);
    }
    for (int i = 0; i < args.size() && !bad(); i++) {
        const Param& p = f->params[i];
        if (p.ref && given[i].addr >= 0) {
            if (given[i].type != p.type) fail(line, text(names.of(p.name), " must be a ", typeName(p.type), ", not a ", typeName(given[i].type), "."));
            pushVar(p.name, p.type, given[i].addr, true);
            continue;
        }
        int a = grab(p.type->cells(), line);
        if (p.type->kind == K_STRUCT) for (int k = 0; k < p.type->cells(); k++) mem.write(a + k, mem.cells[given[i].addr + k]);
        else mem.write(a, given[i].c);
        pushVar(p.name, p.type, a, false);
    }
    addStep(f->line, text("Call `", names.of(f->name), "`", with, "."));
    for (MemberInit& m : f->inits) {
        const Field* fd = f->owner->field(m.name);
        construct(fd->type, self + fd->offset, m.args, true, f->line);
    }
    Flow flow = bad() ? STOP : exec(f->body);
    if (!bad() && flow != RETURN && f->ret && f->ret->kind != K_VOID && names.of(f->name) != "main")
        fail(f->endLine, text(names.of(f->name), " should return a ", typeName(f->ret), ", but it reached its end without a return."));
    r = mine.ret;
    if (!r.type) r.type = syn->tVoid;
    if (mine.call >= 0) calls[mine.call].to = steps.size() - 1;
    if (silent) quiet--;
    quiet++;
    leave(savedTop, savedSp);
    quiet--;
    frame = savedFrame;
    depth--;
    if (hush) addStep(line, *hush);
    return r;
}
Vm::Val Vm::ev(Expr* e) {
    Val r;
    if (bad()) return r;
    auto give = [&](Type* t, Cell c) { r.type = t; r.c = c; return r; };
    switch (e->kind) {
        case E_NUMBER: return give(syn->tInt, intCell(e->number > 2147483647.0 ? 2147483647 : (int)e->number));
        case E_REAL: return give(syn->tDouble, realCell(e->number));
        case E_CHAR: return give(syn->tChar, intCell((int)e->number));
        case E_BOOL: return give(syn->tBool, intCell((int)e->number));
        case E_STRING: return give(syn->tString, strCell(strings.id(e->str)));
        case E_NULL: return give(syn->tNull, ptrCell(0));
        case E_THIS: return keep(e, give(syn->ptr(syn->make(K_STRUCT, nullptr, 0, frame->selfDef)), ptrCell(frame->self)));
        case E_NAME: {
            const Str& n = names.of(e->name);
            if (n == "INT_MAX" || n == "INT_MIN") return give(syn->tInt, intCell(n == "INT_MAX" ? 2147483647 : (int)0x80000000));
            return keep(e, load(lv(e), e));
        }
        case E_INDEX: {
            if (e->a->kind != E_INDEX) {                                    // s[i] on a string
                bool isStr = false;
                if (e->a->kind == E_NAME) { Val p = lv(e->a); if (bad()) return r; isStr = p.type->kind == K_STRING; }
                if (isStr) {
                    Val s = ev(e->a), i = ev(e->b);
                    if (bad()) return r;
                    Str v = strings.of(s.c.i);
                    if (i.c.i < 0 || i.c.i >= v.size()) { fail(e->line, text(src(e), " is outside the text. Its places are 0 to ", v.size() - 1, ", and this asks for ", i.c.i, ".")); return r; }
                    return keep(e, give(syn->tChar, intCell((unsigned char)v[i.c.i])));
                }
            }
            return keep(e, load(lv(e), e));
        }
        case E_MEMBER: return keep(e, load(lv(e), e));
        case E_UNARY: {
            if (e->op == '*') return keep(e, load(lv(e), e));
            if (e->op == '&') { Val p = lv(e->a); if (bad()) return r; return keep(e, give(syn->ptr(p.type), ptrCell(p.addr))); }
            if (e->op == OP2('+', '+') || e->op == OP2('-', '-')) {
                Val p = lv(e->a), old = load(p, e->a), one = give(syn->tInt, intCell(1));
                Val v = arith(e->op == OP2('+', '+') ? '+' : '-', old, one, e);
                store(p, v, e->line);
                return keep(e, load(p, e->a));
            }
            Val v = ev(e->a);
            if (bad()) return r;
            if (e->op == '!') return give(syn->tBool, intCell(!truth(v, e->a)));
            if (!v.type->number()) { fail(e->line, text(opText(e->op), " needs a number.")); return r; }
            if (e->op == '~') return give(syn->tInt, intCell(~v.c.i));
            if (v.type->kind == K_DOUBLE) return give(syn->tDouble, realCell(e->op == '-' ? -v.c.d : v.c.d));
            return give(syn->tInt, intCell(e->op == '-' ? (int)(0u - (unsigned)v.c.i) : v.c.i));
        }
        case E_POSTFIX: {
            Val p = lv(e->a), old = load(p, e->a), one = give(syn->tInt, intCell(1));
            Val v = arith(e->op == OP2('+', '+') ? '+' : '-', old, one, e);
            store(p, v, e->line);
            if (!bad()) keep(e->a, load(p, e->a));
            return keep(e, old);
        }
        case E_BINARY: { Val v = evBinary(e); if (!bad() && v.type->scalar()) keep(e, v); return v; }
        case E_ASSIGN: {
            if (e->op == '=') {
                Val v = e->b->kind == E_LIST ? Val() : ev(e->b);            // right side first
                Val p = lv(e->a);
                if (bad()) return r;
                if (e->b->kind == E_LIST) fillList(p.type, p.addr, e->b); else store(p, v, e->line);
                if (bad() || !p.type->scalar()) return p;
                r = p; r.c = mem.cells[p.addr];
                return keep(e, r);
            }
            Val p = lv(e->a), old = load(p, e->a), by = bad() ? Val() : ev(e->b);
            Val v = arith(e->op >> 8, old, by, e);
            store(p, v, e->line);
            if (bad()) return r;
            r = p; r.c = mem.cells[p.addr];
            return keep(e, r);
        }
        case E_CHOOSE: return keep(e, ev(truth(ev(e->a), e->a) ? e->b : e->c));
        case E_CALL: { Val v = evCall(e); if (!bad() && v.type->scalar()) keep(e, v); return v; }
        case E_NEW: case E_NEWARRAY: {
            int n = 1;
            if (e->kind == E_NEWARRAY) {
                Val v = ev(e->a);
                if (bad()) return r;
                n = v.c.i;
                if (n < 0) { fail(e->line, text("An array cannot have ", n, " places.")); return r; }
            }
            int b = mem.allocate(e->type, n, e->kind == E_NEWARRAY, e->line);
            if (b < 0) { fail(e->line, "The heap is full. Is something making nodes forever?"); return r; }
            int addr = mem.blocks[b].addr;
            Vec<Expr*> none;
            if (e->kind == E_NEW) construct(e->type, addr, e->args, e->op, e->line);
            else for (int i = 0; i < n && !bad(); i++) {
                int at0 = addr + i * e->type->cells();
                if (e->b && i < e->b->args.size()) fillList(e->type, at0, e->b->args[i]);
                else if (e->op || e->type->kind == K_STRUCT) construct(e->type, at0, none, e->op, e->line);
            }
            if (!quiet) touches.push(Touch{addr, true});
            return keep(e, give(syn->ptr(e->type), ptrCell(addr)));
        }
        case E_DELETE: {
            Val p = ev(e->a);
            if (bad()) return r;
            if (p.type->kind != K_PTR) { fail(e->line, text("delete needs a pointer, but ", src(e->a), " is a ", typeName(p.type), ".")); return r; }
            r.type = syn->tVoid;
            if (p.c.i == 0) { e->shown.clear(); return r; }                 // deleting null does nothing
            int b = mem.blockAt(p.c.i);
            if (p.c.i < Memory::HEAP) { fail(e->line, text(src(e->a), " points to a normal variable. Only memory from new can be deleted.")); return r; }
            if (b < 0) { fail(e->line, text(src(e->a), " was already deleted. Deleting twice breaks the heap.")); return r; }
            if (mem.blocks[b].addr != p.c.i) { fail(e->line, "delete needs the address that new returned, not a place in the middle."); return r; }
            if (mem.blocks[b].array != (e->op == 1)) { fail(e->line, mem.blocks[b].array ? "This memory came from new[], so use delete[]." : "This memory came from new, so use delete without [ ]."); return r; }
            if (!quiet) e->shown = show(p.type, p.c);
            if (mem.blocks[b].elem->kind == K_STRUCT) for (int i = 0; i < mem.blocks[b].count; i++) destroy(mem.blocks[b].elem, p.c.i + i * mem.blocks[b].elem->cells(), e->line);
            if (!bad()) mem.release(b);
            return r;
        }
        case E_CAST: {
            Val v = ev(e->a);
            if (bad()) return r;
            v.addr = -1;
            convert(v, e->type, e->line);
            return keep(e, v);
        }
        case E_MAKE: {
            int addr = grab(e->type->cells(), e->line);
            construct(e->type, addr, e->args, true, e->line);
            r.type = e->type; r.addr = addr;
            return r;
        }
        case E_SIZEOF: {
            Type* t = e->type;
            if (!t) { Val v = lv(e->a); if (bad()) return r; t = v.type; }
            return give(syn->tInt, intCell(t->cells() * 4));                // every word is 4 bytes here
        }
        case E_LIST: fail(e->line, "A { } list can only be used to fill a variable when it is made."); return r;
    }
    return r;
}

// ---------------------------------------------------------------- statements
bool Vm::test(Expr* e, const char* yes, const char* no) {
    since = clock;
    bool t = truth(ev(e), e);
    if (bad()) return false;
    if (!quiet) {
        Str with = explain(e), code = src(e);
        Str n = text("`", code, "`");
        if (with == "true" || with == "false" || with == code) n += t ? " is true. " : " is false. ";
        else n += text(" is `", with, t ? "`: true. " : "`: false. ");
        addStep(e->line, text(n, t ? yes : no));
        steps.back().truth = t;
        steps.back().ask = code;
    }
    return t;
}

Vm::Flow Vm::exec(Stmt* s) {
    if (bad()) return STOP;
    const Scope* savedTop = top;
    int savedSp = sp;
    auto stop = [&] { return bad() ? STOP : NEXT; };

    switch (s->kind) {
        case S_EMPTY: case S_CASE: return NEXT;
        case S_BREAK: addStep(s->line, "Leave the loop."); return BREAK;
        case S_CONTINUE: addStep(s->line, "Skip to the next round."); return CONTINUE;

        case S_BLOCK: {
            for (Stmt* b : s->body) {
                Flow f = exec(b);
                if (f != NEXT) { if (f != STOP) leave(savedTop, savedSp); return f; }
            }
            leave(savedTop, savedSp);
            return stop();
        }
        case S_VARS: {
            since = clock;
            for (VarDecl& d : s->vars) if (!declare(d, false)) return STOP;
            if (quiet) return NEXT;
            Str n;
            const Scope* v = top;
            Vec<const Scope*> made;
            for (int i = 0; i < s->vars.size(); i++, v = v->below) made.push(v);
            for (int i = made.size() - 1; i >= 0; i--) {
                const Scope* m = made[i];
                const VarDecl& d = s->vars[made.size() - 1 - i];
                if (!n.empty()) n += " ";
                const Cell& c = mem.cells[m->addr];
                bool fresh = d.init && (d.init->kind == E_NEW || d.init->kind == E_NEWARRAY);
                if (m->ref) n += text("`", names.of(m->name), "` is another name for `", src(d.init), "`.");
                else if (fresh && d.init->kind == E_NEW) n += text("Make a new ", typeName(d.init->type), " holding ", show(m->type, c), ". `", names.of(m->name), "` points at it.");
                else if (fresh) n += text("Make a new array of ", mem.blocks[mem.blockAt(c.i)].count, " on the heap. `", names.of(m->name), "` points at it.");
                else if (m->type->kind == K_ARRAY) n += text("Make an array `", names.of(m->name), "` with ", m->type->len, " places.");
                else if (m->type->kind == K_STRUCT) n += text("Make a ", typeName(m->type), " called `", names.of(m->name), "`.");
                else if (c.kind == 'u') n += text("Make `", names.of(m->name), "`. It has no value yet.");
                else if (c.kind == 'p' && c.i) n += text("Make `", names.of(m->name), "`, pointing to ", show(m->type, c), ".");
                else n += text("Make `", names.of(m->name), "` = ", show(m->type, c), ".");
            }
            addStep(s->line, n);
            return stop();
        }
        case S_EXPR: {
            since = clock;
            Expr* e = s->e;
            int mark = output.size();
            Val v = ev(e);
            if (bad()) return STOP;
            if (quiet) return NEXT;
            Str n;
            if (e->kind == E_ASSIGN) {
                if (!v.type->scalar()) n = text("Copy into `", src(e->a), "`.");
                else if (e->b->kind == E_NEW && e->op == '=') n = text("Make a new ", typeName(e->b->type), " holding ", show(v.type, v.c), ". `", placeText(e->a), "` points at it.");
                else n = text("`", placeText(e->a), "` ", becomes(v.type, v.c), ".");
            } else if (e->kind == E_POSTFIX || (e->kind == E_UNARY && (e->op == OP2('+', '+') || e->op == OP2('-', '-'))))
                n = text("`", placeText(e->a), "` becomes ", e->a->shown, ".");
            else if (e->kind == E_DELETE) n = e->shown.empty() ? text("`", src(e->a), "` is null, so there is nothing to delete.") : text("Delete ", e->shown, ". Its memory goes back to the heap.");
            else if (e->kind == E_BINARY && isCout(e)) {
                Str said = output.sub(mark);
                if (said == "\n") n = "Print a new line.";
                else { while (said.size() && said[said.size() - 1] == '\n') said = said.sub(0, said.size() - 1); n = text("Print \"", said, "\"."); }
            } else if (e->kind == E_CALL && e->a->kind == E_NAME && names.of(e->a->name) == "swap" && !syn->findFunc(e->a->name, 2))
                n = text("Swap `", placeText(e->args[0]), "` and `", placeText(e->args[1]), "`.");
            else if (e->kind == E_CALL) return NEXT;                        // its own steps already told the story
            else n = text("Work out `", src(e), "`.");
            addStep(s->line, n);
            return stop();
        }
        case S_IF: {
            if (test(s->e, "Do the next part.", s->no ? "Go to the else part." : "Skip it.")) return exec(s->yes);
            return bad() ? STOP : s->no ? exec(s->no) : NEXT;
        }
        case S_WHILE: case S_DO: {
            bool first = s->kind == S_DO;
            while (!bad() && (first || test(s->e, "Go round the loop.", "The loop ends."))) {
                first = false;
                Flow f = exec(s->yes);
                if (f == BREAK) break;
                if (f == RETURN || f == STOP) return f;
            }
            return stop();
        }
        case S_FOR: {
            if (s->first) exec(s->first);
            while (!bad() && (!s->e || test(s->e, "Go round the loop.", "The loop ends."))) {
                Flow f = exec(s->yes);
                if (f == BREAK) break;
                if (f == RETURN) { leave(savedTop, savedSp); return f; }
                if (f == STOP) return f;
                if (s->step) {
                    since = clock;
                    Val v = ev(s->step);
                    if (bad()) return STOP;
                    Expr* st = s->step;
                    if (st->kind == E_ASSIGN) addStep(s->line, text("`", placeText(st->a), "` ", becomes(v.type, v.c), "."));
                    else if (st->a && (st->kind == E_POSTFIX || st->kind == E_UNARY)) addStep(s->line, text("`", src(st->a), "` becomes ", st->a->seen > since ? st->a->shown : st->shown, "."));
                    else addStep(s->line, text("Work out `", src(st), "`."));
                }
            }
            if (bad()) return STOP;
            leave(savedTop, savedSp);
            return stop();
        }
        case S_SWITCH: {
            since = clock;
            Val v = ev(s->e);
            if (bad()) return STOP;
            int from = -1;
            for (int i = 0; i < s->body.size(); i++) {
                Stmt* b = s->body[i];
                if (b->kind != S_CASE) continue;
                if (!b->e) { if (from < 0) from = i; continue; }
                Val c = ev(b->e);
                if (bad()) return STOP;
                if (num(c.c) == num(v.c)) { from = i; break; }
            }
            addStep(s->line, text("`", src(s->e), "` is ", show(v.type, v.c), ". ", from < 0 ? "No case matches." : "Jump to its case."));
            for (int i = from; i >= 0 && i < s->body.size(); i++) {
                Flow f = exec(s->body[i]);
                if (f == BREAK) break;
                if (f != NEXT) { if (f != STOP) leave(savedTop, savedSp); return f; }
            }
            leave(savedTop, savedSp);
            return stop();
        }
        case S_RETURN: {
            since = clock;
            Str who = names.of(frame->fn->name);
            if (!s->e) { addStep(s->line, text("`", who, "` is done. Go back to where it was called.")); return RETURN; }
            Val v = ev(s->e);
            if (bad()) return STOP;
            if (frame->fn->ret->kind == K_VOID) { fail(s->line, text(who, " is void, so it cannot return a value.")); return STOP; }
            if (!convert(v, frame->fn->ret, s->line)) return STOP;
            frame->ret = v;
            frame->ret.addr = v.type->kind == K_STRUCT ? v.addr : -1;
            if (!quiet) {
                Str val = v.type->scalar() ? show(v.type, v.c) : Str("a ") + typeName(v.type);
                calls[frame->call].result = val;
                addStep(s->line, text("`", who, "` returns ", val, "."));
                if (v.c.kind == 'p') steps.back().held = v.c.i;
            }
            return bad() ? STOP : RETURN;
        }
    }
    return NEXT;
}

// ---------------------------------------------------------------- what can still be reached?
// The marking half of a garbage collector: start from every variable, follow
// every pointer, breadth first. A live block that is never reached is a leak.
void Vm::walkFrames(const Scope* from, Vec<int>& roots) const {
    auto range = [&](int addr, int n) { for (int i = 0; i < n; i++) if (mem.cells[addr + i].kind == 'p' && mem.cells[addr + i].i) roots.push(mem.cells[addr + i].i); };
    for (const Global& g : globals) range(g.addr, g.type->cells());
    for (const Scope* s = from; s; s = s->below) if (!s->frame) range(s->addr, s->type->cells());
}
Vec<char> Vm::reachable() const {
    Vec<char> mark;
    mark.resize(mem.blocks.size());
    Vec<int> roots;
    walkFrames(steps[at].scope, roots);
    if (steps[at].held) roots.push(steps[at].held);
    Queue<int> todo;
    auto visit = [&](int addr) {
        if (addr < Memory::HEAP) return;
        int b = mem.blockAt(addr);
        if (b >= 0 && !mark[b]) { mark[b] = 1; todo.enqueue(b); }
    };
    for (int r : roots) visit(r);
    while (!todo.empty()) {
        const Block& b = mem.blocks[todo.dequeue()];
        for (int i = 0; i < b.cells; i++) if (mem.cells[b.addr + i].kind == 'p') visit(mem.cells[b.addr + i].i);
    }
    return mark;
}
