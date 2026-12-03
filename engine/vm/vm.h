// vm.h - our own little C++.
//
//   source text --Lexer--> tokens --Parser--> syntax tree --Vm--> steps
//
// The Vm runs the tree against a simulated memory (globals, stack, heap). Every
// change is written to a log that can be played forwards or backwards, which is
// what makes the time slider work.
#pragma once
#include "../ds/avl.h"
#include "../ds/hashmap.h"

// ---------------------------------------------------------------- names
// Every identifier is stored once and then handled as a small number.
class Names {
public:
    HashMap<Str, int> index;
    Vec<Str> all;
    int id(const Str& s) {
        if (int* found = index.find(s)) return *found;
        all.push(s);
        return index[s] = all.size() - 1;
    }
    const Str& of(int i) const { return all[i]; }
};
extern Names names;

// ---------------------------------------------------------------- tokens
enum TokenKind { T_END, T_WORD, T_KEYWORD, T_TYPE, T_NUMBER, T_REAL, T_STRING, T_CHAR, T_OP, T_COMMENT, T_HASH };

struct Token {
    TokenKind kind = T_END;
    int start = 0, end = 0, line = 1;
    int op = 0;                 // for T_OP: the characters packed into one number, e.g. OP2('-','>')
    int name = -1;              // for words: index in `names`
    double number = 0;
    Str str;                    // decoded text of "strings" and 'c'
};
inline constexpr int OP1(char a) { return a; }
inline constexpr int OP2(char a, char b) { return a * 256 + b; }
inline constexpr int OP3(char a, char b, char c) { return (a * 256 + b) * 256 + c; }

struct Directive { int line; Str text; };       // a comment that starts with //@
struct Problem { int line = 0; Str text; bool any() const { return line > 0; } void clear() { line = 0; text.clear(); } };

// With keepComments the result also holds comments and # lines (for colouring the editor).
Vec<Token> lex(const Str& src, bool keepComments, Vec<Directive>* notes, Problem* problem);

// ---------------------------------------------------------------- types
enum Kind { K_VOID, K_INT, K_BOOL, K_CHAR, K_DOUBLE, K_STRING, K_NULL, K_PTR, K_ARRAY, K_STRUCT };
struct StructDef;
struct Type {
    Kind kind;
    Type* elem = nullptr;       // what a pointer points at / what an array holds
    int len = 0;                // array length
    StructDef* def = nullptr;
    int cells() const;          // how many memory words one value takes
    bool scalar() const { return kind != K_ARRAY && kind != K_STRUCT && kind != K_VOID; }
    bool number() const { return kind == K_INT || kind == K_BOOL || kind == K_CHAR || kind == K_DOUBLE; }
};
Str typeName(const Type* t);

// ---------------------------------------------------------------- syntax tree
enum ExprKind {
    E_NUMBER, E_REAL, E_STRING, E_CHAR, E_BOOL, E_NULL, E_THIS, E_NAME, E_UNARY, E_POSTFIX, E_BINARY, E_ASSIGN,
    E_CHOOSE, E_CALL, E_MEMBER, E_INDEX, E_NEW, E_NEWARRAY, E_DELETE, E_CAST, E_MAKE, E_LIST, E_SIZEOF
};
struct Func;
struct Expr {
    ExprKind kind;
    int op = 0;                 // operator, or 1 for -> and delete[]
    Expr *a = nullptr, *b = nullptr, *c = nullptr;
    Vec<Expr*> args;
    int name = -1;
    double number = 0;
    Str str;
    Type* type = nullptr;
    int line = 0, start = 0, end = 0;
    int seen = 0;               // the moment this was last evaluated ...
    Str shown;                  // ... and the value it had, for the explanations
};

enum StmtKind { S_EXPR, S_VARS, S_IF, S_WHILE, S_DO, S_FOR, S_RETURN, S_BREAK, S_CONTINUE, S_BLOCK, S_SWITCH, S_CASE, S_EMPTY };
struct VarDecl { int name; Type* type; bool ref = false; Expr* init = nullptr; Vec<Expr*> args; bool hasArgs = false; int line = 0; };
struct Stmt {
    StmtKind kind;
    Expr *e = nullptr, *step = nullptr;
    Stmt *first = nullptr, *yes = nullptr, *no = nullptr;
    Vec<Stmt*> body;
    Vec<VarDecl> vars;
    int line = 0;
};

struct Param { int name; Type* type; bool ref; };
struct MemberInit { int name; Vec<Expr*> args; };
struct Func {
    int name = -1;
    Type* ret = nullptr;
    Vec<Param> params;
    Stmt* body = nullptr;
    StructDef* owner = nullptr;
    bool ctor = false, dtor = false;
    Vec<MemberInit> inits;
    int line = 0, endLine = 0;
};
struct Field { int name; Type* type; int offset; Expr* init; };
struct StructDef {
    int name;
    Vec<Field> fields;
    Vec<Func*> methods;
    int cells = 0;
    bool defined = false;
    int line = 0;
    const Field* field(int n) const { for (const Field& f : fields) if (f.name == n) return &f; return nullptr; }
    Func* method(int n, int argc) const {
        Func* any = nullptr;
        for (Func* f : methods) if (f->name == n && !f->ctor && !f->dtor) { any = f; if (f->params.size() == argc) return f; }
        return any;
    }
    Func* ctor(int argc) const { for (Func* f : methods) if (f->ctor && f->params.size() == argc) return f; return nullptr; }
    bool hasCtor() const { for (Func* f : methods) if (f->ctor) return true; return false; }
    Func* dtor() const { for (Func* f : methods) if (f->dtor) return f; return nullptr; }
};

// Owns everything the parser creates.
struct Syntax {
    Str source;
    Vec<Token> tokens;
    Vec<Directive> notes;
    Vec<Type*> types;
    Vec<Expr*> exprs;
    Vec<Stmt*> stmts;
    Vec<Func*> funcs;                   // every function, methods included
    Vec<StructDef*> structs;
    Vec<VarDecl> globals;
    Problem problem;

    Type *tVoid, *tInt, *tBool, *tChar, *tDouble, *tString, *tNull;
    Syntax();
    ~Syntax();
    Syntax(const Syntax&) = delete;
    Type* make(Kind k, Type* elem = nullptr, int len = 0, StructDef* def = nullptr);   // same request, same pointer
    Type* ptr(Type* t) { return make(K_PTR, t); }
    StructDef* findStruct(int name) const { for (StructDef* s : structs) if (s->name == name) return s; return nullptr; }
    Func* findFunc(int name, int argc) const;
    Str textOf(const Expr* e) const { return source.sub(e->start, e->end - e->start); }
};
void parse(Syntax& out, const Str& source);
Str closestName(const Str& wrong, const Vec<Str>& options);     // "did you mean ...?"

// For the syntax-tree picture.
struct AstNode { Str label; Vec<int> kids; int line; };
int describe(const Syntax& syn, const Stmt* s, Vec<AstNode>& out);
int describe(const Syntax& syn, const Expr* e, Vec<AstNode>& out);

// ---------------------------------------------------------------- memory
// One cell is one 4-byte word: an int, a bool, a char, a pointer ...
struct Cell { char kind = 'u'; int i = 0; double d = 0; };     // u = never set, i, d, p = pointer, s = string

struct Block {                          // one `new`
    int addr, cells;
    Type* elem;
    int count;
    bool array, live;
    int line;
};
struct Change { char kind; int at; Cell before, after; };       // w = write, n = new, d = delete

class Memory {
public:
    static const int GLOBALS = 16, STACK = 4000, HEAP = 20000, TOP = 60000;
    Vec<Cell> cells;
    Vec<Block> blocks;
    AvlMap<int, int> byAddress;         // live heap blocks: address -> index in blocks
    Vec<Change> log;
    int now = 0;                        // how many log entries are applied

    Memory() { cells.resize(TOP); }
    void reset();
    void write(int at, const Cell& c);
    int allocate(Type* elem, int count, bool array, int line);   // returns a block index, -1 if full
    void release(int block);
    int blockAt(int addr) const;        // live block holding this address, or -1
    void seek(int t);                   // play the log to entry t
    void forget() { while (log.size() > now) if (log.pop().kind == 'n') blocks.pop(); }     // drop the undone future
};
inline Str hexAddr(int cell) { char b[16]; snprintf(b, 16, "0x%X", 0x1000 + cell * 4); return Str(b); }

// ---------------------------------------------------------------- the recording
// Scopes form a persistent stack: each one points at what was below it and is
// never changed, so every step can keep its own full call stack for free.
struct Scope {
    const Scope* below;
    bool frame;                         // true: a function starts here
    int name;
    Type* type;
    int addr;
    bool ref;
    Str title;                          // "insert(node = 50, key = 42)"
    int call;                           // index in calls
};
struct Touch { int addr; bool write; };
struct Step {
    int line = 0;
    int changes = 0;                    // memory log position after this step
    const Scope* scope = nullptr;
    int printed = 0;                    // how much output so far
    int touchFrom = 0, touchTo = 0;
    int truth = -1;                     // for conditions: 0 or 1
    int call = -1;
    int held = 0;                       // a pointer that is being returned right now
    Str note;                           // plain English
    Str ask;                            // the condition, for "what happens next?"
};
struct Call { int parent; Str label, result; int from, to; int depth; };

struct Global { int name; Type* type; int addr; };

class Vm {
public:
    Syntax* syn = nullptr;
    Memory mem;
    Vec<Step> steps;
    Vec<Touch> touches;
    Vec<Call> calls;
    Vec<Global> globals;
    Str output;
    Problem problem;
    int at = 0;                         // the step being shown
    HashMap<int, Str> hushed;           // functions that run as one step, with what to say about them

    Vm() {}
    ~Vm();
    Vm(const Vm&) = delete;

    bool load(const Str& source);       // parse and set up globals
    void restart();                     // back to a clean memory
    // Runs a call like insert(42). Steps are added after the current one.
    bool run(const Str& call, bool silent = false);
    void seek(int step);
    Func* findFunc(const char* name) const;
    const Global* findGlobal(int name) const;
    const Global* findGlobal(const char* n) const { return findGlobal(names.id(n)); }
    void poke(int addr, int value);     // the user edits a number directly
    void addStep(int line, const Str& note);

    Str show(const Type* t, const Cell& c) const;       // "42", "null", "→ 42"
    Str showPlain(const Type* t, const Cell& c) const;  // what cout prints
    const Str& stringAt(int id) const { return strings.of(id); }
    Vec<char> reachable() const;        // per block: can any variable still get to it?
    Str nameOfPlace(int addr) const;

private:
    struct Val { Type* type = nullptr; Cell c; int addr = -1; };
    struct Frame { Func* fn = nullptr; int self = -1; StructDef* selfDef = nullptr; Val ret; int call = -1; };
    enum Flow { NEXT, BREAK, CONTINUE, RETURN, STOP };

    Vec<Scope*> scopes;
    Names strings;
    const Scope* top = nullptr;
    Frame* frame = nullptr;
    int sp = Memory::STACK;
    int depth = 0, quiet = 0, clock = 0;
    const Scope* crashTop = nullptr;    // the call stack at the moment something went wrong
    int crashCall = -1;
    int touchMark = 0;
    int globalsEnd = Memory::GLOBALS;
    int since = 0;                      // clock when the current statement began

    void fail(int line, const Str& why);
    bool bad() const { return problem.any(); }
    const Scope* pushVar(int name, Type* t, int addr, bool ref);
    int grab(int cells, int line);
    void leave(const Scope* saved, int savedSp);

    Val ev(Expr* e);                    // value
    Val lv(Expr* e);                    // place (has an address)
    Val evBinary(Expr* e);
    Val evCall(Expr* e);
    Val evNative(Expr* e, const Str& n, bool& handled);
    Val evStringMethod(Expr* e, const Val& s);
    void print(Expr* e);
    Val load(const Val& place, Expr* e);
    void store(const Val& place, Val v, int line);
    bool convert(Val& v, Type* to, int line);
    Val arith(int op, Val x, Val y, Expr* e);
    bool truth(const Val& v, Expr* e);
    bool checkPlace(int addr, int line, const char* doing);
    int offsetPtr(const Val& p, int n, Expr* e);
    int construct(Type* t, int addr, Vec<Expr*>& args, bool given, int line);
    void fillList(Type* t, int addr, Expr* list);
    void zero(Type* t, int addr);
    Val callFunc(Func* f, Vec<Expr*>& args, int self, int line);
    void destroy(Type* t, int addr, int line);
    bool declare(VarDecl& d, bool global);

    Flow exec(Stmt* s);
    bool test(Expr* e, const char* yes, const char* no);
    Val keep(Expr* e, const Val& v);    // remember the value for explain()
    Str explain(const Expr* e) const;
    Str placeText(const Expr* e) const;
    Str becomes(const Type* t, const Cell& c) const;
    const Scope* findVar(int name) const;
    Str src(const Expr* e) const { return syn->textOf(e); }
    Str labelOf(const StructDef* d, int addr) const;
    void walkFrames(const Scope* from, Vec<int>& roots) const;
};
