// gapbuffer.h - the text of the code editor.
//
// The text sits in one array with a gap where the cursor is. Typing drops a
// letter into the gap: O(1), no matter how long the file is. Moving the
// cursor slides letters from one side of the gap to the other.
#pragma once
#include "str.h"

class GapBuffer {
    Vec<char> a;
    int gapStart = 0, gapEnd = 0;       // the gap is a[gapStart .. gapEnd-1]

public:
    long moved = 0, typed = 0;

    GapBuffer() { a.resize(64); gapEnd = 64; }
    int size() const { return a.size() - (gapEnd - gapStart); }
    int gapAt() const { return gapStart; }
    int gapSize() const { return gapEnd - gapStart; }
    int rawSize() const { return a.size(); }
    char raw(int i) const { return a[i]; }
    char at(int i) const { return i < gapStart ? a[i] : a[i + gapEnd - gapStart]; }

    void moveGap(int pos) {
        while (gapStart > pos) { a[--gapEnd] = a[--gapStart]; moved++; }
        while (gapStart < pos) { a[gapStart++] = a[gapEnd++]; moved++; }
    }
    void insert(int pos, const Str& s) {
        moveGap(pos);
        if (gapSize() < s.size()) {
            int extra = a.size() + s.size();
            int tail = a.size() - gapEnd;
            int oldEnd = gapEnd;
            a.resize(a.size() + extra);
            for (int i = tail - 1; i >= 0; i--) a[oldEnd + extra + i] = a[oldEnd + i];
            gapEnd = oldEnd + extra;
        }
        for (int i = 0; i < s.size(); i++) a[gapStart++] = s[i];
        typed += s.size();
    }
    Str erase(int pos, int n) {
        Str gone = slice(pos, n);
        moveGap(pos);
        gapEnd += gone.size();          // deleting only widens the gap
        return gone;
    }
    Str slice(int pos, int n) const {
        Str s;
        for (int i = pos; i < pos + n && i < size(); i++) s += at(i);
        return s;
    }
    Str all() const { return slice(0, size()); }
    void set(const Str& s) { gapStart = 0; gapEnd = a.size(); insert(0, s); }
};
