// parser.cpp - turns tokens into a syntax tree by recursive descent.
// Each grammar rule is one function that calls the functions below it.
#include "vm.h"
#include "../ds/trie.h"

// ---------------------------------------------------------------- types and ownership
int Type::cells() const {
    if (kind == K_VOID) return 0;
    if (kind == K_ARRAY) return len * elem->cells();
    if (kind == K_STRUCT) return def->cells;
    return 1;
}
Str typeName(const Type* t) {
    if (!t) return "?";
    switch (t->kind) {
        case K_VOID: return "void";
        case K_INT: return "int";
        case K_BOOL: return "bool";
        case K_CHAR: return "char";
        case K_DOUBLE: return "double";
        case K_STRING: return "string";
        case K_NULL: return "null";
        case K_PTR: return typeName(t->elem) + "*";
        case K_STRUCT: return names.of(t->def->name);
        case K_ARRAY: {
            Str dims;
            const Type* e = t;
            for (; e->kind == K_ARRAY; e = e->elem) dims += text("[", e->len, "]");
            return typeName(e) + dims;
        }
    }
    return "?";
}
Syntax::Syntax() {
    tVoid = make(K_VOID); tInt = make(K_INT); tBool = make(K_BOOL); tChar = make(K_CHAR);
    tDouble = make(K_DOUBLE); tString = make(K_STRING); tNull = make(K_NULL);
}
Syntax::~Syntax() {
    for (Type* t : types) delete t;
    for (Expr* e : exprs) delete e;
    for (Stmt* s : stmts) delete s;
    for (Func* f : funcs) delete f;
    for (StructDef* s : structs) delete s;
}
Type* Syntax::make(Kind k, Type* elem, int len, StructDef* def) {
    for (Type* t : types) if (t->kind == k && t->elem == elem && t->len == len && t->def == def) return t;
    Type* t = new Type{k, elem, len, def};
    types.push(t);
    return t;
}
Func* Syntax::findFunc(int name, int argc) const {
    Func* any = nullptr;
    for (Func* f : funcs)
        if (!f->owner && f->name == name) { if (!any || !any->body) any = f; if (f->params.size() == argc && f->body) return f; }
    return any;
}
Str closestName(const Str& wrong, const Vec<Str>& options) {
    Str best;
    int bestD = wrong.size() <= 3 ? 2 : 3;          // must be closer than this
    Vec<int> table;
    for (const Str& o : options) {
        int d = editDistance(wrong, o, table);
        if (d > 0 && d < bestD) { bestD = d; best = o; }
    }
    return best;
}

// ---------------------------------------------------------------- the parser
class Parser {
    Syntax& syn;
    int p = 0;
    HashMap<int, int> constants;                     // const int N = 8;
    StructDef* inside = nullptr;

    const Token& t(int ahead = 0) const { int i = p + ahead; return syn.tokens[i < syn.tokens.size() ? i : syn.tokens.size() - 1]; }
    bool is(int op) const { return t().kind == T_OP && t().op == op; }
    bool isAt(int ahead, int op) const { return t(ahead).kind == T_OP && t(ahead).op == op; }
    bool word(const char* w) const { return t().kind == T_KEYWORD && names.of(t().name) == w; }
    bool bad() const { return syn.problem.any(); }
    Str here() const {
        if (t().kind == T_END) return "the end of the code";
        return text("\"", syn.source.sub(t().start, t().end - t().start), "\"");
    }
    void fail(const Str& why, int line = 0) { if (!bad()) { syn.problem.line = line ? line : t().line; syn.problem.text = why; } }
    bool eat(int op) { if (!is(op)) return false; p++; return true; }
    bool eatWord(const char* w) { if (!word(w)) return false; p++; return true; }
    void want(char op, const char* after) {
        if (eat(op)) return;
        int line = p > 0 ? syn.tokens[p - 1].line : 1;      // blame the line that should have had it
        fail(text("There should be a ", op, " ", after, ", before ", here(), "."), line);
    }
    Expr* expr(ExprKind k) { Expr* e = new Expr(); e->kind = k; e->line = t().line; e->start = t().start; syn.exprs.push(e); return e; }
    Expr* close(Expr* e) { e->end = p > 0 ? syn.tokens[p - 1].end : 0; return e; }
    Stmt* stmt(StmtKind k) { Stmt* s = new Stmt(); s->kind = k; s->line = t().line; syn.stmts.push(s); return s; }

    // ---- types ----
    bool startsType(int ahead = 0) const {
        const Token& k = t(ahead);
        if (k.kind == T_TYPE) return true;
        if (k.kind == T_KEYWORD) { const Str& w = names.of(k.name); return w == "const" || w == "struct" || w == "static" || w == "class"; }
        return k.kind == T_WORD && syn.findStruct(k.name) && !isAt(ahead + 1, OP2(':', ':'));
    }
    Type* baseType(bool* isConst = nullptr) {
        while (word("const") || word("static")) { if (word("const") && isConst) *isConst = true; p++; }
        if (word("struct") || word("class")) p++;
        Type* r = nullptr;
        if (t().kind == T_TYPE) {
            const Str& w = names.of(t().name);
            if (w == "int" || w == "long" || w == "short" || w == "unsigned") {
                while (t().kind == T_TYPE && (names.of(t().name) == "int" || names.of(t().name) == "long" ||
                                              names.of(t().name) == "short" || names.of(t().name) == "unsigned")) p++;
                return syn.tInt;
            }
            if (w == "bool") r = syn.tBool;
            else if (w == "char") r = syn.tChar;
            else if (w == "double" || w == "float") r = syn.tDouble;
            else if (w == "void") r = syn.tVoid;
            else if (w == "string") r = syn.tString;
            p++;                                    // auto: r stays null
        } else if (t().kind == T_WORD) {
            StructDef* d = syn.findStruct(t().name);
            if (!d) { fail(text(here(), " is not a type I know.")); return syn.tInt; }
            r = syn.make(K_STRUCT, nullptr, 0, d);
            p++;
        } else fail(text("I expected a type here, not ", here(), "."));
        while (word("const")) { if (isConst) *isConst = true; p++; }
        return r;
    }
    Type* stars(Type* base, bool& ref) {
        ref = false;
        while (is('*') || is('&') || word("const")) {
            if (is('*')) base = syn.ptr(base ? base : syn.tInt);
            if (is('&')) ref = true;
            p++;
        }
        return base;
    }
    // Array sizes must be known before the program runs.
    int constant(Expr* e) {
        if (!e) return 0;
        if (e->kind == E_NUMBER) return (int)e->number;
        if (e->kind == E_NAME) if (int* v = constants.find(e->name)) return *v;
        if (e->kind == E_BINARY) {
            int a = constant(e->a), b = constant(e->b);
            switch (e->op) { case '+': return a + b; case '-': return a - b; case '*': return a * b; case '/': return b ? a / b : 0; }
        }
        fail("The size of an array must be a constant. For a size you only know later, use new int[n].", e->line);
        return 1;
    }
    Type* dims(Type* base, bool paramList, Expr* init = nullptr) {
        Vec<int> sizes;
        while (eat('[')) {
            if (is(']')) sizes.push(-1);
            else sizes.push(constant(expression()));
            want(']', "after the array size");
            if (bad()) return base;
        }
        (void)init;
        for (int i = sizes.size() - 1; i >= 0; i--) {
            if (paramList && i == 0) return syn.ptr(base);          // int a[] as a parameter is a pointer
            base = syn.make(K_ARRAY, base, sizes[i]);
        }
        return base;
    }

    // ---- expressions, weakest operator first ----
    Expr* expression() { return assignment(); }

    Expr* assignment() {
        Expr* left = choose();
        if (bad()) return left;
        int op = t().kind == T_OP ? t().op : 0;
        if (op == '=' || op == OP2('+', '=') || op == OP2('-', '=') || op == OP2('*', '=') || op == OP2('/', '=') || op == OP2('%', '=')) {
            Expr* e = expr(E_ASSIGN);
            e->start = left->start; e->line = left->line;
            e->op = op;
            p++;
            e->a = left;
            e->b = is('{') ? list() : assignment();
            return close(e);
        }
        return left;
    }
    Expr* choose() {
        Expr* q = binary(0);
        if (!is('?')) return q;
        Expr* e = expr(E_CHOOSE);
        e->start = q->start;
        p++;
        e->a = q;
        e->b = assignment();
        want(':', "between the two choices of ?");
        e->c = assignment();
        return close(e);
    }
    static int strength(int op) {
        switch (op) {
            case OP2('|', '|'): return 1;
            case OP2('&', '&'): return 2;
            case '|': return 3;
            case '^': return 4;
            case '&': return 5;
            case OP2('=', '='): case OP2('!', '='): return 6;
            case '<': case '>': case OP2('<', '='): case OP2('>', '='): return 7;
            case OP2('<', '<'): case OP2('>', '>'): return 8;
            case '+': case '-': return 9;
            case '*': case '/': case '%': return 10;
        }
        return 0;
    }
    // Precedence climbing: keep taking operators that bind tighter than `level`.
    Expr* binary(int level) {
        Expr* left = unary();
        while (!bad() && t().kind == T_OP) {
            int op = t().op, s = strength(op);
            if (s == 0 || s <= level) break;
            Expr* e = expr(E_BINARY);
            e->start = left->start; e->line = left->line;
            e->op = op;
            p++;
            e->a = left;
            e->b = binary(s);
            left = close(e);
        }
        return left;
    }
    Expr* unary() {
        int op = t().kind == T_OP ? t().op : 0;
        if (op == '-' || op == '!' || op == '*' || op == '&' || op == '+' || op == '~' || op == OP2('+', '+') || op == OP2('-', '-')) {
            Expr* e = expr(E_UNARY);
            e->op = op;
            p++;
            e->a = unary();
            return close(e);
        }
        if (word("new")) return makeNew();
        if (word("delete")) {
            Expr* e = expr(E_DELETE);
            p++;
            if (eat('[')) { want(']', "in delete[]"); e->op = 1; }
            e->a = unary();
            return close(e);
        }
        if (word("sizeof")) {
            Expr* e = expr(E_SIZEOF);
            p++;
            want('(', "after sizeof");
            if (startsType()) { bool r; e->type = stars(baseType(), r); } else e->a = expression();
            want(')', "to close sizeof");
            return close(e);
        }
        if (is('(') && startsType(1)) {                 // (int)x
            Expr* e = expr(E_CAST);
            p++;
            bool r;
            e->type = stars(baseType(), r);
            want(')', "after the type in a cast");
            e->a = unary();
            return close(e);
        }
        return postfix(primary());
    }
    Expr* makeNew() {
        Expr* e = expr(E_NEW);
        p++;
        bool r;
        Type* base = stars(baseType(), r);
        e->type = base;
        if (eat('[')) {
            e->kind = E_NEWARRAY;
            e->a = expression();
            want(']', "after the size");
            if (is('[')) fail("new can only make one dimension at a time. Make an array of pointers, then a row for each.");
            if (eat('(')) { want(')', "after new[]"); e->op = 1; }
            else if (is('{')) { e->b = list(); e->op = 1; }
        } else if (eat('(')) { arguments(e->args, ')'); e->op = 1; }
        else if (eat('{')) { arguments(e->args, '}'); e->op = 1; }
        return close(e);
    }
    void arguments(Vec<Expr*>& out, char end) {
        while (!bad() && !is(end)) {
            out.push(is('{') ? list() : assignment());
            if (!eat(',')) break;
        }
        want(end, "to close the list");
    }
    Expr* list() {
        Expr* e = expr(E_LIST);
        p++;
        arguments(e->args, '}');
        return close(e);
    }
    Expr* primary() {
        const Token& k = t();
        if (k.kind == T_NUMBER || k.kind == T_REAL) { Expr* e = expr(k.kind == T_NUMBER ? E_NUMBER : E_REAL); e->number = k.number; p++; return close(e); }
        if (k.kind == T_STRING) { Expr* e = expr(E_STRING); e->str = k.str; p++; while (t().kind == T_STRING) { e->str += t().str; p++; } return close(e); }
        if (k.kind == T_CHAR) { Expr* e = expr(E_CHAR); e->number = k.str.size() ? (unsigned char)k.str[0] : 0; p++; return close(e); }
        if (word("true") || word("false")) { Expr* e = expr(E_BOOL); e->number = word("true"); p++; return close(e); }
        if (word("nullptr") || word("NULL")) { Expr* e = expr(E_NULL); p++; return close(e); }
        if (word("this")) { Expr* e = expr(E_THIS); p++; return close(e); }
        if (word("static_cast")) {
            Expr* e = expr(E_CAST);
            p++;
            want('<', "after static_cast");
            bool r;
            e->type = stars(baseType(), r);
            want('>', "after the type");
            want('(', "after static_cast<...>");
            e->a = expression();
            want(')', "to close the cast");
            return close(e);
        }
        if (eat('(')) {
            Expr* e = expression();
            want(')', "to match the (");
            return e;
        }
        if (k.kind == T_TYPE && isAt(1, '(')) {              // int(x)
            Expr* e = expr(E_CAST);
            e->type = baseType();
            p++;
            e->a = expression();
            want(')', "to close the cast");
            return close(e);
        }
        if (k.kind == T_WORD) {
            if (syn.findStruct(k.name) && (isAt(1, '(') || isAt(1, '{'))) {    // Node(5) without new
                Expr* e = expr(E_MAKE);
                e->type = baseType();
                char end = is('(') ? ')' : '}';
                p++;
                arguments(e->args, end);
                return close(e);
            }
            static const char* missing[] = {"vector", "map", "set", "unordered_map", "unordered_set", "queue", "stack", "priority_queue", "list", "deque", "pair"};
            if (isAt(1, '<')) for (const char* m : missing) if (names.of(k.name) == m)
                fail(text("There is no ready-made ", m, " here. In this lab you build it yourself."));
            if (names.of(k.name) == "cin") fail("cin cannot read from a keyboard here. Put the value in the code, or pass it to a function.");
            if (names.of(k.name) == "std" && isAt(1, OP2(':', ':'))) { p += 2; return primary(); }
            Expr* e = expr(E_NAME);
            e->name = k.name;
            p++;
            return close(e);
        }
        fail(text("I did not expect ", here(), " here."));
        return expr(E_NULL);
    }
    Expr* postfix(Expr* e) {
        while (!bad()) {
            if (is('(')) {
                Expr* c = expr(E_CALL);
                c->start = e->start; c->line = e->line;
                p++;
                c->a = e;
                arguments(c->args, ')');
                e = close(c);
            } else if (is('[')) {
                Expr* c = expr(E_INDEX);
                c->start = e->start; c->line = e->line;
                p++;
                c->a = e;
                c->b = expression();
                want(']', "after the index");
                e = close(c);
            } else if (is('.') || is(OP2('-', '>'))) {
                Expr* c = expr(E_MEMBER);
                c->start = e->start; c->line = e->line;
                c->op = is('.') ? 0 : 1;
                p++;
                if (t().kind != T_WORD) { fail(text("A name should come after ", c->op ? "->" : ".", ", not ", here(), ".")); return e; }
                c->a = e;
                c->name = t().name;
                p++;
                e = close(c);
            } else if (is(OP2('+', '+')) || is(OP2('-', '-'))) {
                Expr* c = expr(E_POSTFIX);
                c->start = e->start; c->line = e->line;
                c->op = t().op;
                p++;
                c->a = e;
                e = close(c);
            } else break;
        }
        return e;
    }

    // ---- statements ----
    void variables(Vec<VarDecl>& out) {
        bool isConst = false;
        Type* base = baseType(&isConst);
        do {
            VarDecl d;
            d.line = t().line;
            d.type = stars(base, d.ref);
            if (t().kind != T_WORD) { fail(text("A variable needs a name here, not ", here(), ".")); return; }
            d.name = t().name;
            p++;
            if (is('[')) d.type = dims(d.type, false);
            if (eat('=')) d.init = is('{') ? list() : assignment();
            else if (is('{')) d.init = list();
            else if (eat('(')) { arguments(d.args, ')'); d.hasArgs = true; }
            if (bad()) return;
            if (d.type && d.type->kind == K_ARRAY && d.type->len < 0) {         // int a[] = {1, 2, 3}
                int n = d.init && d.init->kind == E_LIST ? d.init->args.size() : d.init && d.init->kind == E_STRING ? d.init->str.size() + 1 : 0;
                if (!n) { fail("An array with empty [] needs its values after it, like int a[] = {1, 2, 3};", d.line); return; }
                d.type = syn.make(K_ARRAY, d.type->elem, n);
            }
            if (d.type && d.type->kind == K_VOID) { fail("A variable cannot be void.", d.line); return; }
            if (d.type && d.type->kind == K_STRUCT && !d.type->def->defined) { fail(text(typeName(d.type), " has not been defined yet."), d.line); return; }
            if (!d.type && !d.init) { fail("auto needs a value to copy its type from.", d.line); return; }
            if (isConst && d.init && d.init->kind == E_NUMBER) constants[d.name] = (int)d.init->number;
            out.push(d);
        } while (eat(','));
        want(';', "at the end of this line");
    }
    Stmt* block() {
        Stmt* s = stmt(S_BLOCK);
        want('{', "to open the block");
        while (!bad() && !is('}')) {
            if (t().kind == T_END) { fail(text("The { on line ", s->line, " is never closed with a }."), s->line); break; }
            s->body.push(statement());
        }
        eat('}');
        return s;
    }
    Stmt* statement() {
        if (is('{')) return block();
        if (is(';')) { Stmt* s = stmt(S_EMPTY); p++; return s; }
        if (word("if")) {
            Stmt* s = stmt(S_IF);
            p++;
            want('(', "after if");
            s->e = expression();
            want(')', "after the condition");
            s->yes = statement();
            if (eatWord("else")) s->no = statement();
            return s;
        }
        if (word("while")) {
            Stmt* s = stmt(S_WHILE);
            p++;
            want('(', "after while");
            s->e = expression();
            want(')', "after the condition");
            s->yes = statement();
            return s;
        }
        if (word("do")) {
            Stmt* s = stmt(S_DO);
            p++;
            s->yes = statement();
            if (!eatWord("while")) fail("do { ... } must end with while (...);");
            want('(', "after while");
            s->e = expression();
            want(')', "after the condition");
            want(';', "after do-while");
            return s;
        }
        if (word("for")) {
            Stmt* s = stmt(S_FOR);
            p++;
            want('(', "after for");
            if (is(';')) p++;
            else if (startsType()) { s->first = stmt(S_VARS); variables(s->first->vars); }
            else { s->first = stmt(S_EXPR); s->first->e = expression(); want(';', "after the first part of for"); }
            if (!is(';')) s->e = expression();
            want(';', "after the condition of for");
            if (!is(')')) s->step = expression();
            want(')', "to close for");
            s->yes = statement();
            return s;
        }
        if (word("return")) {
            Stmt* s = stmt(S_RETURN);
            p++;
            if (!is(';')) s->e = expression();
            want(';', "after return");
            return s;
        }
        if (word("break") || word("continue")) {
            Stmt* s = stmt(word("break") ? S_BREAK : S_CONTINUE);
            p++;
            want(';', "at the end of this line");
            return s;
        }
        if (word("switch")) {
            Stmt* s = stmt(S_SWITCH);
            p++;
            want('(', "after switch");
            s->e = expression();
            want(')', "after the value");
            Stmt* b = block();
            for (Stmt* x : b->body) s->body.push(x);
            return s;
        }
        if (word("case") || word("default")) {
            Stmt* s = stmt(S_CASE);
            bool d = word("default");
            p++;
            if (!d) s->e = choose();
            want(':', "after case");
            return s;
        }
        if (word("try") || word("throw") || word("goto") || word("template") || word("enum") || word("typedef")) {
            fail(text("This small C++ does not include ", here(), "."));
            return stmt(S_EMPTY);
        }
        if (startsType() && !(t().kind == T_TYPE && isAt(1, '('))) {
            Stmt* s = stmt(S_VARS);
            variables(s->vars);
            return s;
        }
        Stmt* s = stmt(S_EXPR);
        s->e = expression();
        want(';', "at the end of this line");
        return s;
    }

    // ---- functions, structs and the whole file ----
    void params(Func* f) {
        if (word("void") || (t().kind == T_TYPE && names.of(t().name) == "void" && isAt(1, ')'))) p++;
        while (!bad() && !is(')')) {
            Param a;
            a.type = stars(baseType(), a.ref);
            if (!a.type) { fail("auto cannot be used for a parameter."); return; }
            a.name = -1;
            if (t().kind == T_WORD) { a.name = t().name; p++; }
            if (is('[')) a.type = dims(a.type, true);
            f->params.push(a);
            if (is('=')) { fail("Default values for parameters are not supported. Write the value at the call."); return; }
            if (!eat(',')) break;
        }
        want(')', "after the parameters");
    }
    Func* function(int name, Type* ret, StructDef* owner, bool ctor, bool dtor, int line) {
        Func* f = new Func();
        f->name = name; f->ret = ret; f->owner = owner; f->ctor = ctor; f->dtor = dtor; f->line = line;
        syn.funcs.push(f);
        want('(', "after the function name");
        params(f);
        while (eatWord("const")) {}
        if (ctor && eat(':')) {                       // Node(int d) : data(d), next(nullptr)
            do {
                MemberInit m;
                if (t().kind != T_WORD) { fail("The list after : should name the fields, like data(d)."); return f; }
                m.name = t().name;
                p++;
                char end = is('{') ? '}' : ')';
                if (!eat('(') && !eat('{')) { fail("Each field in the list needs a value in brackets."); return f; }
                arguments(m.args, end);
                f->inits.push(m);
            } while (!bad() && eat(','));
        }
        if (eat(';')) return f;                        // only a prototype
        f->body = block();
        f->endLine = p > 0 ? syn.tokens[p - 1].line : line;
        return f;
    }
    void addMethod(StructDef* d, Func* f) {
        for (int i = 0; i < d->methods.size(); i++) {  // a body given later replaces the prototype
            Func* m = d->methods[i];
            if (m->name == f->name && m->ctor == f->ctor && m->dtor == f->dtor && m->params.size() == f->params.size() && !m->body) { d->methods[i] = f; return; }
        }
        d->methods.push(f);
    }
    void structure() {
        int line = t().line;
        p++;
        if (t().kind != T_WORD) { fail("A struct needs a name."); return; }
        int name = t().name;
        p++;
        StructDef* d = syn.findStruct(name);
        if (!d) { d = new StructDef(); d->name = name; syn.structs.push(d); }
        if (eat(';')) return;
        if (is(':')) { fail("Inheritance is not supported here. Data structures rarely need it."); return; }
        d->line = line;
        want('{', "after the name");
        inside = d;
        while (!bad() && !is('}')) {
            if (t().kind == T_END) { fail(text("The { of ", names.of(name), " is never closed."), line); break; }
            if ((word("public") || word("private") || word("protected")) && isAt(1, ':')) { p += 2; continue; }
            int at = t().line;
            if (is('~')) { p++; p++; addMethod(d, function(name, syn.tVoid, d, false, true, at)); continue; }
            if (t().kind == T_WORD && t().name == name && isAt(1, '(')) { p++; addMethod(d, function(name, syn.tVoid, d, true, false, at)); continue; }
            if (word("template") || word("friend") || word("virtual") || word("enum")) { fail(text("This small C++ does not include ", here(), ".")); break; }
            if (!startsType()) { fail(text("I expected a field or a method here, not ", here(), ".")); break; }
            Type* base = baseType();
            bool ref;
            Type* ty = stars(base, ref);
            if (word("operator")) { fail("Operator overloading is not supported here."); break; }
            if (t().kind != T_WORD) { fail(text("I expected a name here, not ", here(), ".")); break; }
            int member = t().name;
            if (isAt(1, '(')) { p++; addMethod(d, function(member, ty, d, false, false, at)); continue; }
            while (true) {
                Field f{member, ty, 0, nullptr};
                p++;
                if (is('[')) f.type = dims(ty, false);
                if (eat('=')) f.init = is('{') ? list() : assignment();
                if (bad()) return;
                if (!f.type || (f.type->kind == K_STRUCT && !f.type->def->defined)) { fail(text("A ", names.of(name), " cannot hold a whole ", typeName(f.type), ". Did you mean a pointer: ", typeName(f.type), "*?"), at); return; }
                f.offset = d->cells;
                d->cells += f.type->cells();
                d->fields.push(f);
                if (!eat(',')) break;
                ty = stars(base, ref);
                if (t().kind != T_WORD) { fail("I expected another field name after the comma."); return; }
                member = t().name;
            }
            want(';', "after the field");
        }
        inside = nullptr;
        eat('}');
        d->defined = true;
        if (!bad()) want(';', text("after the closing } of ", names.of(name)).c());
    }

public:
    explicit Parser(Syntax& s) : syn(s) { constants[names.id("INT_MAX")] = 2147483647; }

    void file() {
        while (!bad() && t().kind != T_END) {
            if (word("using")) { while (t().kind != T_END && !is(';')) p++; eat(';'); continue; }
            if (is(';')) { p++; continue; }
            if ((word("struct") || word("class")) && t(1).kind == T_WORD && (isAt(2, '{') || isAt(2, ';') || isAt(2, ':'))) { structure(); continue; }
            if (word("template")) { fail("Templates are not supported. Write the struct for int first."); return; }
            if (word("enum") || word("typedef")) { fail(text("This small C++ does not include ", here(), ".")); return; }
            int line = t().line;
            // List::List(...)  and  List::~List()
            if (t().kind == T_WORD && syn.findStruct(t().name) && isAt(1, OP2(':', ':'))) {
                StructDef* d = syn.findStruct(t().name);
                p += 2;
                bool dtor = eat('~');
                int n = t().name;
                p++;
                addMethod(d, function(n, syn.tVoid, d, !dtor, dtor, line));
                continue;
            }
            if (!startsType()) {
                fail(t().kind == T_WORD || t().kind == T_KEYWORD ? text("Code like ", here(), " has to be inside a function, such as main().")
                                                                 : text("I did not expect ", here(), " here."));
                return;
            }
            int save = p;
            bool ref;
            Type* ty = stars(baseType(), ref);
            if (bad()) return;
            if (t().kind == T_WORD && syn.findStruct(t().name) && isAt(1, OP2(':', ':'))) {       // void List::add(...)
                StructDef* d = syn.findStruct(t().name);
                p += 2;
                int n = t().name;
                p++;
                addMethod(d, function(n, ty, d, false, false, line));
                continue;
            }
            if (t().kind == T_WORD && isAt(1, '(')) {
                int n = t().name;
                p++;
                function(n, ty, nullptr, false, false, line);
                continue;
            }
            p = save;
            variables(syn.globals);
        }
    }
    Expr* single() { Expr* e = expression(); if (!bad() && t().kind != T_END) fail(text("I did not expect ", here(), " here.")); return e; }
};

// ---------------------------------------------------------------- checking names before running
// Walks the tree with a stack of visible names, so a typo is found even on a
// line that never runs, and can be answered with the closest real name.
class Checker {
    Syntax& syn;
    Vec<int> visible;
    Func* fn = nullptr;

    void fail(int line, const Str& why) { if (!syn.problem.any()) { syn.problem.line = line; syn.problem.text = why; } }
    static bool builtin(const Str& n) {
        static const char* known[] = {"cout", "cerr", "endl", "max", "min", "abs", "swap", "sqrt", "rand", "INT_MAX", "INT_MIN", "pow", "std", "floor"};
        for (const char* k : known) if (n == k) return true;
        return false;
    }
    void unknown(int name, int line, const char* what) {
        Vec<Str> options;
        for (int v : visible) options.push(names.of(v));
        for (Func* f : syn.funcs) if (!f->ctor && !f->dtor) options.push(names.of(f->name));
        Str near = closestName(names.of(name), options);
        fail(line, text("There is no ", what, " called ", names.of(name), near.empty() ? Str(".") : text(". Did you mean ", near, "?")));
    }
    void call(Expr* e) {
        Expr* f = e->a;
        if (f->kind == E_NAME) {
            if (Func* m = fn && fn->owner ? fn->owner->method(f->name, e->args.size()) : nullptr) { count(m, e); return; }
            if (Func* g = syn.findFunc(f->name, e->args.size())) { count(g, e); return; }
            if (!builtin(names.of(f->name))) unknown(f->name, e->line, "function");
        } else if (f->kind == E_MEMBER) {
            expr(f->a);
            bool any = false;
            Vec<Str> options;
            for (StructDef* d : syn.structs) for (Func* m : d->methods) { if (m->name == f->name) any = true; options.push(names.of(m->name)); }
            const Str& n = names.of(f->name);
            if (!any && !(n == "length" || n == "size" || n == "substr" || n == "empty")) {
                Str near = closestName(n, options);
                fail(e->line, text("No struct has a method called ", n, near.empty() ? Str(".") : text(". Did you mean ", near, "?")));
            }
        } else fail(e->line, "Only functions can be called with ( ).");
    }
    void count(Func* f, Expr* e) {
        if (!f->body) fail(e->line, text(names.of(f->name), " is declared but its body is never written."));
        if (f->params.size() != e->args.size())
            fail(e->line, text(names.of(f->name), " takes ", f->params.size(), f->params.size() == 1 ? " value" : " values", " but this call gives it ", e->args.size(), "."));
    }
    void expr(Expr* e) {
        if (!e || syn.problem.any()) return;
        if (e->kind == E_NAME) {
            if (visible.indexOf(e->name) >= 0 || builtin(names.of(e->name)) || syn.findFunc(e->name, 0)) return;
            if (fn && fn->owner && fn->owner->field(e->name)) return;
            unknown(e->name, e->line, "variable");
            return;
        }
        if (e->kind == E_CALL) { call(e); for (Expr* a : e->args) expr(a); return; }
        if (e->kind == E_MEMBER) {
            bool any = false;
            Vec<Str> options;
            for (StructDef* d : syn.structs) for (Field& f : d->fields) { if (f.name == e->name) any = true; options.push(names.of(f.name)); }
            if (!any) {
                Str near = closestName(names.of(e->name), options);
                fail(e->line, text("No struct has a field called ", names.of(e->name), near.empty() ? Str(".") : text(". Did you mean ", near, "?")));
            }
        }
        if (e->kind == E_THIS && !(fn && fn->owner)) fail(e->line, "this only exists inside a method.");
        expr(e->a); expr(e->b); expr(e->c);
        for (Expr* a : e->args) expr(a);
    }
    void vars(Vec<VarDecl>& v) {
        for (VarDecl& d : v) { expr(d.init); for (Expr* a : d.args) expr(a); visible.push(d.name); }
    }
    void stmt(Stmt* s) {
        if (!s || syn.problem.any()) return;
        int mark = visible.size();
        vars(s->vars);
        if (s->first) { vars(s->first->vars); expr(s->first->e); }
        expr(s->e);
        expr(s->step);
        stmt(s->yes);
        stmt(s->no);
        for (Stmt* b : s->body) stmt(b);
        if (s->kind != S_VARS) while (visible.size() > mark) visible.pop();
    }

public:
    explicit Checker(Syntax& s) : syn(s) {}
    void run() {
        vars(syn.globals);
        for (Func* f : syn.funcs) {
            fn = f;
            int mark = visible.size();
            for (Param& a : f->params) visible.push(a.name);
            for (MemberInit& m : f->inits) {
                if (!f->owner->field(m.name)) fail(f->line, text(names.of(f->owner->name), " has no field called ", names.of(m.name), "."));
                for (Expr* a : m.args) expr(a);
            }
            stmt(f->body);
            while (visible.size() > mark) visible.pop();
        }
    }
    void one(Expr* e) { vars(syn.globals); expr(e); }
};

void parse(Syntax& out, const Str& source) {
    out.source = source;
    out.tokens = lex(source, false, &out.notes, &out.problem);
    if (out.problem.any()) return;
    Parser(out).file();
    if (!out.problem.any()) Checker(out).run();
}

// Parses one expression that uses an already loaded program, e.g. "insert(42)".
// Its positions refer to its own small text, so it is kept in `extra`.
Expr* parseCall(Syntax& syn, const Str& code) {
    Vec<Token> saved = std::move(syn.tokens);
    Str source = syn.source;
    syn.source = code;
    syn.tokens = lex(code, false, nullptr, &syn.problem);
    Expr* e = nullptr;
    if (!syn.problem.any()) e = Parser(syn).single();
    if (!syn.problem.any()) Checker(syn).one(e);
    syn.tokens = std::move(saved);
    syn.source = source;
    return e;
}

// ---------------------------------------------------------------- drawing the tree
Str opText(int op) {
    Str s;
    if (op > 65535) s += (char)(op >> 16);
    if (op > 255) s += (char)(op >> 8 & 255);
    s += (char)(op & 255);
    return s;
}
static int add(Vec<AstNode>& out, const Str& label, int line) { out.push(AstNode{label, Vec<int>(), line}); return out.size() - 1; }

int describe(const Syntax& syn, const Expr* e, Vec<AstNode>& out) {
    Str l;
    switch (e->kind) {
        case E_NAME: l = names.of(e->name); break;
        case E_NULL: l = "nullptr"; break;
        case E_THIS: l = "this"; break;
        case E_UNARY: l = opText(e->op); break;
        case E_POSTFIX: l = opText(e->op); break;
        case E_BINARY: case E_ASSIGN: l = opText(e->op); break;
        case E_CHOOSE: l = "? :"; break;
        case E_CALL: l = "call"; break;
        case E_MEMBER: l = text(e->op ? "->" : ".", names.of(e->name)); break;
        case E_INDEX: l = "[ ]"; break;
        case E_NEW: l = text("new ", typeName(e->type)); break;
        case E_NEWARRAY: l = text("new ", typeName(e->type), "[]"); break;
        case E_DELETE: l = e->op ? "delete[]" : "delete"; break;
        case E_CAST: case E_MAKE: l = typeName(e->type); break;
        case E_LIST: l = "{ }"; break;
        case E_SIZEOF: l = "sizeof"; break;
        default: l = syn.textOf(e);
    }
    int me = add(out, l, e->line);
    const Expr* kids[] = {e->a, e->b, e->c};
    for (const Expr* k : kids) if (k) { int id = describe(syn, k, out); out[me].kids.push(id); }
    for (const Expr* k : e->args) { int id = describe(syn, k, out); out[me].kids.push(id); }
    return me;
}
int describe(const Syntax& syn, const Stmt* s, Vec<AstNode>& out) {
    static const char* label[] = {"", "declare", "if", "while", "do", "for", "return", "break", "continue", "{ }", "switch", "case", ";"};
    if (s->kind == S_EXPR) return describe(syn, s->e, out);
    int me = add(out, label[s->kind], s->line);
    auto link = [&](int id) { out[me].kids.push(id); };
    for (const VarDecl& d : s->vars) {
        int v = add(out, text(typeName(d.type), " ", names.of(d.name)), d.line);
        link(v);
        if (d.init) { int id = describe(syn, d.init, out); out[v].kids.push(id); }
    }
    if (s->first) link(describe(syn, s->first, out));
    if (s->e) link(describe(syn, s->e, out));
    if (s->step) link(describe(syn, s->step, out));
    if (s->yes) link(describe(syn, s->yes, out));
    if (s->no) link(describe(syn, s->no, out));
    for (const Stmt* b : s->body) link(describe(syn, b, out));
    return me;
}
