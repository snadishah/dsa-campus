#include "lesson.h"
#include "../vm/vm.h"

Str trim(const Str& s) {
    int a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\n' || s[a] == '\t')) a++;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\n' || s[b - 1] == '\t')) b--;
    return s.sub(a, b - a);
}
Vec<Str> split(const Str& s, char by) {
    Vec<Str> out;
    Str cur;
    for (int i = 0; i < s.size(); i++) {
        if (s[i] == by) { out.push(trim(cur)); cur.clear(); } else cur += s[i];
    }
    out.push(trim(cur));
    return out;
}

// The name of the first function that starts after this line: the first word
// followed by ( once the note has ended.
static Str nextFunction(const Vec<Token>& tokens, int line) {
    for (int i = 0; i + 1 < tokens.size(); i++)
        if (tokens[i].line > line && tokens[i].kind == T_WORD && tokens[i + 1].kind == T_OP && tokens[i + 1].op == '(') return names.of(tokens[i].name);
    return Str();
}

Lesson readLesson(const Str& id, const Str& source) {
    Lesson l;
    l.id = id;
    l.source = source;
    Vec<Directive> notes;
    Vec<Token> tokens = lex(source, false, &notes, nullptr);
    for (const Directive& n : notes) {
        int space = n.text.find(" ");
        Str key = space < 0 ? n.text : n.text.sub(0, space), rest = space < 0 ? Str() : trim(n.text.sub(space + 1));
        if (key == "name") l.name = rest;
        else if (key == "family") l.family = rest;
        else if (key == "about") l.about = rest;
        else if (key == "used") l.used = rest;
        else if (key == "open") l.open = rest;
        else if (key == "show") l.show = rest;
        else if (key == "labels") l.labels = split(rest, ',');
        else if (key == "setup") l.setup = nextFunction(tokens, n.line);
        else if (key == "quiet") { l.quiet.push(nextFunction(tokens, n.line)); l.quietNote.push(rest); }
        else if (key == "edit") { Vec<Str> p = split(rest, ' '); l.editArray = p[0]; if (p.size() > 1) l.editCount = p[1]; }
        else if (key == "view") { int s = rest.find(" "); l.view = s < 0 ? rest : rest.sub(0, s); if (s >= 0) l.viewArgs = rest.sub(s + 1); }
        else if (key == "op") {
            Vec<Str> part = split(rest, '|');
            Op op;
            op.label = part[0];
            op.func = nextFunction(tokens, n.line);
            op.line = n.line;
            if (part.size() > 1 && !part[1].empty())
                for (const Str& p : split(part[1], ' ')) {
                    int eq = p.find("=");
                    if (eq < 0) continue;
                    OpParam a;
                    a.name = p.sub(0, eq);
                    a.value = p.sub(eq + 1);
                    if (a.value.size() >= 2 && (a.value[0] == '"' || a.value[0] == '\'')) {
                        a.quoted = a.value[0] == '"';
                        a.letter = !a.quoted;
                        a.value = a.value.sub(1, a.value.size() - 2);
                    }
                    op.params.push(a);
                }
            if (part.size() > 2) op.cost = part[2];
            if (part.size() > 3) op.hint = part[3];
            if (!op.func.empty()) l.ops.push(op);
        }
    }
    if (l.ops.empty()) {
        bool hasMain = false;
        for (int i = 0; i + 1 < tokens.size(); i++)
            if (tokens[i].kind == T_WORD && names.of(tokens[i].name) == "main" && tokens[i + 1].op == '(') hasMain = true;
        if (hasMain) { Op op; op.label = "Run main"; op.func = "main"; l.ops.push(op); }
    }
    return l;
}
