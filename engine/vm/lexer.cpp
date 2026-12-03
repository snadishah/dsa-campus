// lexer.cpp - cuts the source text into tokens.
#include "vm.h"

Names names;

static HashMap<Str, int>& keywords() {
    static HashMap<Str, int> table;
    if (table.size() == 0) {
        const char* types[] = {"int", "bool", "char", "double", "float", "void", "string", "long", "short", "unsigned", "auto"};
        const char* words[] = {"if", "else", "while", "for", "do", "return", "break", "continue", "struct", "class", "public",
                               "private", "protected", "new", "delete", "true", "false", "nullptr", "NULL", "const", "this",
                               "switch", "case", "default", "using", "namespace", "sizeof", "static", "virtual", "template",
                               "typename", "typedef", "enum", "try", "catch", "throw", "goto", "static_cast", "friend", "operator"};
        for (const char* t : types) table[t] = T_TYPE;
        for (const char* w : words) table[w] = T_KEYWORD;
    }
    return table;
}

static bool letter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
static bool digit(char c) { return c >= '0' && c <= '9'; }

static char escaped(char c) {
    switch (c) { case 'n': return '\n'; case 't': return '\t'; case '0': return '\0'; case 'r': return '\r'; default: return c; }
}

Vec<Token> lex(const Str& src, bool keep, Vec<Directive>* notes, Problem* problem) {
    Vec<Token> out;
    const char* s = src.c();
    int n = src.size(), i = 0, line = 1;

    while (i < n) {
        char c = s[i];
        if (c == '\n') { line++; i++; continue; }
        if (c == ' ' || c == '\t' || c == '\r') { i++; continue; }

        Token t;
        t.start = i;
        t.line = line;

        if (c == '/' && i + 1 < n && s[i + 1] == '/') {
            while (i < n && s[i] != '\n') i++;
            if (notes && i - t.start > 3 && s[t.start + 2] == '@') {
                int from = t.start + 3;
                while (from < i && s[from] == ' ') from++;
                notes->push(Directive{line, src.sub(from, i - from)});
            }
            t.kind = T_COMMENT; t.end = i;
            if (keep) out.push(t);
            continue;
        }
        if (c == '/' && i + 1 < n && s[i + 1] == '*') {
            i += 2;
            while (i + 1 < n && !(s[i] == '*' && s[i + 1] == '/')) { if (s[i] == '\n') line++; i++; }
            i = i + 2 < n ? i + 2 : n;
            t.kind = T_COMMENT; t.end = i;
            if (keep) out.push(t);
            continue;
        }
        if (c == '#') {                                 // #include is not needed here
            while (i < n && s[i] != '\n') i++;
            t.kind = T_HASH; t.end = i;
            if (keep) out.push(t);
            continue;
        }
        if (letter(c)) {
            while (i < n && (letter(s[i]) || digit(s[i]))) i++;
            Str w = src.sub(t.start, i - t.start);
            int* k = keywords().find(w);
            t.kind = k ? (TokenKind)*k : T_WORD;
            t.name = names.id(w);
        } else if (digit(c) || (c == '.' && i + 1 < n && digit(s[i + 1]))) {
            t.kind = T_NUMBER;
            while (i < n && (digit(s[i]) || s[i] == '.')) { if (s[i] == '.') t.kind = T_REAL; i++; }
            t.number = atof(src.sub(t.start, i - t.start).c());
            if (i < n && (s[i] == 'f' || s[i] == 'L' || s[i] == 'u')) i++;
        } else if (c == '"' || c == '\'') {
            i++;
            while (i < n && s[i] != c && s[i] != '\n') {
                if (s[i] == '\\' && i + 1 < n) { t.str += escaped(s[i + 1]); i += 2; }
                else t.str += s[i++];
            }
            if (i >= n || s[i] != c) {
                if (problem && !problem->any()) { problem->line = line; problem->text = text("This text is missing its closing ", c, "."); }
            } else i++;
            t.kind = c == '"' ? T_STRING : T_CHAR;
        } else {
            static const char* two[] = {"->", "++", "--", "<=", ">=", "==", "!=", "&&", "||", "+=", "-=", "*=", "/=", "%=", "<<", ">>", "::"};
            t.kind = T_OP;
            t.op = c;
            i++;
            for (const char* p : two)
                if (c == p[0] && i < n && s[i] == p[1]) { t.op = OP2(p[0], p[1]); i++; break; }
            if (!strchr("+-*/%=<>!&|(){}[];,.:?~^", c)) {
                if (problem && !problem->any()) { problem->line = line; problem->text = text("\"", c, "\" does not belong in C++ code."); }
            }
        }
        t.end = i;
        out.push(t);
    }
    Token end;
    end.start = end.end = n;
    end.line = line;
    out.push(end);
    return out;
}
