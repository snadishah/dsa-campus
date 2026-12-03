// str.h - a growable string (our own std::string), plus text search with KMP.
#pragma once
#include <cstdio>
#include <cstring>
#include "vec.h"

class Str {
    char* s = nullptr;     // always ends with '\0' when not null
    int len = 0;
    int room = 0;

    void need(int n) {
        if (n + 1 <= room) return;
        int bigger = room ? room : 16;
        while (bigger < n + 1) bigger *= 2;
        s = (char*)realloc(s, bigger);
        if (len == 0) s[0] = 0;
        room = bigger;
    }

public:
    Str() {}
    Str(const char* c) { add(c, (int)strlen(c)); }
    Str(const char* c, int n) { add(c, n); }
    Str(const Str& o) { add(o.s, o.len); }
    Str(Str&& o) noexcept : s(o.s), len(o.len), room(o.room) { o.s = nullptr; o.len = o.room = 0; }
    ~Str() { free(s); }
    Str& operator=(const Str& o) { if (this != &o) { len = 0; if (s) s[0] = 0; add(o.s, o.len); } return *this; }
    Str& operator=(Str&& o) noexcept {
        if (this != &o) { free(s); s = o.s; len = o.len; room = o.room; o.s = nullptr; o.len = o.room = 0; }
        return *this;
    }

    int size() const { return len; }
    bool empty() const { return len == 0; }
    const char* c() const { return s ? s : ""; }
    char operator[](int i) const { return s[i]; }
    void set(int i, char ch) { s[i] = ch; }
    void clear() { len = 0; if (s) s[0] = 0; }

    void add(const char* c, int n) {
        if (n <= 0) return;
        need(len + n);
        memcpy(s + len, c, n);
        len += n;
        s[len] = 0;
    }
    Str& operator+=(const Str& o) { if (&o == this) { Str t(o); add(t.s, t.len); } else add(o.s, o.len); return *this; }
    Str& operator+=(const char* o) { add(o, (int)strlen(o)); return *this; }
    Str& operator+=(char ch) { add(&ch, 1); return *this; }

    bool operator==(const Str& o) const { return len == o.len && (len == 0 || memcmp(s, o.s, len) == 0); }
    bool operator==(const char* o) const { return strcmp(c(), o) == 0; }
    bool operator!=(const Str& o) const { return !(*this == o); }
    bool operator<(const Str& o) const { return strcmp(c(), o.c()) < 0; }

    Str sub(int from, int n = 1 << 30) const {
        if (from < 0) from = 0;
        if (from >= len) return Str();
        if (n > len - from) n = len - from;
        return Str(s + from, n);
    }
    Str lower() const {
        Str r(*this);
        for (int i = 0; i < r.len; i++) if (r.s[i] >= 'A' && r.s[i] <= 'Z') r.s[i] += 32;
        return r;
    }
    bool startsWith(const char* p) const { return strncmp(c(), p, strlen(p)) == 0; }

    // Knuth-Morris-Pratt. `fail[i]` is the longest proper prefix of the pattern
    // that is also a suffix of pattern[0..i], so after a mismatch we never have
    // to move backwards in the text. O(n + m).
    int find(const Str& pat, int from = 0) const {
        int m = pat.len;
        if (m == 0) return from;
        Vec<int> fail;
        fail.push(0);
        for (int i = 1, k = 0; i < m; i++) {
            while (k > 0 && pat.s[i] != pat.s[k]) k = fail[k - 1];
            if (pat.s[i] == pat.s[k]) k++;
            fail.push(k);
        }
        for (int i = from, k = 0; i < len; i++) {
            while (k > 0 && s[i] != pat.s[k]) k = fail[k - 1];
            if (s[i] == pat.s[k]) k++;
            if (k == m) return i - m + 1;
        }
        return -1;
    }
};

inline Str operator+(const Str& a, const Str& b) { Str r(a); r += b; return r; }

// ---- turning things into text: text("a = ", 5, "!") ----
inline void put(Str& o, const char* x) { o += x; }
inline void put(Str& o, const Str& x) { o += x; }
inline void put(Str& o, char x) { o += x; }
inline void put(Str& o, int x) { char b[16]; snprintf(b, 16, "%d", x); o += b; }
inline void put(Str& o, unsigned x) { char b[16]; snprintf(b, 16, "%u", x); o += b; }
inline void put(Str& o, long x) { char b[24]; snprintf(b, 24, "%ld", x); o += b; }
inline void put(Str& o, long long x) { char b[24]; snprintf(b, 24, "%lld", x); o += b; }
inline void put(Str& o, double x) { char b[32]; snprintf(b, 32, "%.6g", x); o += b; }

template <class... A>
Str text(const A&... a) {
    Str o;
    (put(o, a), ...);
    return o;
}

// 12345 -> "12,345"
inline Str commas(long long n) {
    Str d = text(n < 0 ? -n : n), o;
    for (int i = 0; i < d.size(); i++) {
        if (i && (d.size() - i) % 3 == 0) o += ',';
        o += d[i];
    }
    return n < 0 ? text("-", o) : o;
}
