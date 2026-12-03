// json.h - writes the answers that the engine sends to the screen.
//   Json j; j.open(); j.put("name", "SEECS").put("x", 12.5); j.close();
#pragma once
#include <cmath>
#include "ds/str.h"
#include "ds/vec.h"

class Json {
    Str out;
    bool first = true;
    void comma() { if (!first) out += ','; first = false; }
    void quoted(const Str& s) {
        out += '"';
        for (int i = 0; i < s.size(); i++) {
            char c = s[i];
            if (c == '"' || c == '\\') { out += '\\'; out += c; }
            else if (c == '\n') out += "\\n";
            else if (c == '\t') out += "\\t";
            else if ((unsigned char)c >= 32) out += c;
        }
        out += '"';
    }
    void number(double d) { char b[32]; snprintf(b, 32, std::fabs(d - std::round(d)) < 1e-9 ? "%.0f" : "%.3f", d); out += b; }
public:
    Json& name(const char* k) { comma(); quoted(k); out += ':'; first = true; return *this; }
    Json& open() { comma(); out += '{'; first = true; return *this; }
    Json& close() { out += '}'; first = false; return *this; }
    Json& list() { comma(); out += '['; first = true; return *this; }
    Json& end() { out += ']'; first = false; return *this; }
    Json& add(const Str& s) { comma(); quoted(s); return *this; }
    Json& add(const char* s) { return add(Str(s)); }
    Json& add(double d) { comma(); number(d); return *this; }
    Json& add(int d) { return add((double)d); }
    Json& yes(bool b) { comma(); out += b ? "true" : "false"; return *this; }
    template <class T> Json& put(const char* k, const T& v) { name(k); return add(v); }
    Json& flag(const char* k, bool b) { name(k); return yes(b); }
    const Str& str() const { return out; }
};
