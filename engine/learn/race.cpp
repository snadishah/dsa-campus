// race.cpp - see race.h
#include "race.h"
#include "../ds/avl.h"
#include "../ds/hashmap.h"
#include "../ds/sorts.h"
#include <cmath>

const char* const SORT_NAME[SORTS] = {"Bubble", "Selection", "Insertion", "Merge", "Quick", "Heap",
                                      "Shell", "Comb", "Cocktail", "Gnome", "Odd-even", "Radix"};
const char* const FIND_NAME[FINDS] = {"One by one", "Binary", "Jump", "Interpolation", "Exponential", "Ternary"};

struct Roll { unsigned s; int operator()(int n) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (int)(s % (unsigned)n); } };

void raceJson(Json& j, int n, int order, unsigned seed, int lanes) {
    Roll roll{seed * 2654435761u | 1};
    Vec<int> a;
    for (int i = 0; i < n; i++) a.push(order == 3 ? 1 + roll(5) * (n - 1) / 4 : order == 2 ? n - i : i + 1);
    if (order == 0) for (int i = n - 1; i > 0; i--) std::swap(a[i], a[roll(i + 1)]);
    if (order == 1) for (int k = 0; k < n / 8 + 1; k++) { int i = roll(n - 2); std::swap(a[i], a[i + 2]); }
    j.open().name("start").list();
    for (int v : a) j.add(v);
    j.end().name("lanes").list();
    for (int s = 0; s < SORTS; s++) {
        if (!(lanes >> s & 1)) continue;
        RecordingTape t;
        t.a = a;
        sortWith(s, t);
        int compares = 0, moves = 0;
        j.open().put("name", SORT_NAME[s]).put("id", s).name("ops").list();
        for (const auto& o : t.ops) {
            if (o.kind == 'c') compares++; else moves += o.kind == 's' ? 2 : 1;
            j.add(o.kind == 'c' ? 0 : o.kind == 's' ? 1 : 2).add(o.i).add(o.j);
        }
        j.end().put("compares", compares).put("moves", moves).close();
    }
    j.end().close();
}

// Six ways to find a key in a sorted list, each written once. The race uses a reader that writes
// down every place it looks at; the stopwatch uses one that only reads.
struct PlainLook {
    const Vec<int>& a;
    int at(int i) const { return a[i]; }
    int peek(int i) const { return a[i]; }
    void range(int, int) {}
};
struct RecordLook {
    const Vec<int>& a;
    Vec<int> log;                                       // three numbers per look: the place, then the part still in play
    int lo = 0, hi = 0;
    int at(int i) { log.push(i); log.push(lo); log.push(hi); return a[i]; }
    int peek(int i) const { return a[i]; }              // the two ends that interpolation needs for its guess
    void range(int l, int h) { lo = l; hi = h; }
};

template <class R> static int findWith(int which, R& r, int n, int key) {
    if (which == 0) {                                   // one by one
        r.range(0, n - 1);
        for (int i = 0; i < n; i++) if (r.at(i) == key) return i;
        return -1;
    }
    if (which == 2) {                                   // jump search: blocks of about the square root of n
        int step = 1;
        while (step * step < n) step++;
        int prev = 0, i = step - 1;
        r.range(0, n - 1);
        while (i < n - 1 && r.at(i) < key) { prev = i + 1; i += step; r.range(prev, n - 1); }
        if (i > n - 1) i = n - 1;
        r.range(prev, i);
        for (int k = prev; k <= i; k++) if (r.at(k) == key) return k;
        return -1;
    }
    if (which == 3) {                                   // interpolation: guess the place from the size of the key
        int lo = 0, hi = n - 1;
        while (lo <= hi && key >= r.peek(lo) && key <= r.peek(hi)) {
            r.range(lo, hi);
            if (r.peek(hi) == r.peek(lo)) return r.at(lo) == key ? lo : -1;
            int at = lo + (int)((long long)(key - r.peek(lo)) * (hi - lo) / (r.peek(hi) - r.peek(lo)));
            int v = r.at(at);
            if (v == key) return at;
            if (v < key) lo = at + 1; else hi = at - 1;
        }
        return -1;
    }
    if (which == 5) {                                   // ternary: two cuts make three parts
        int lo = 0, hi = n - 1;
        while (lo <= hi) {
            r.range(lo, hi);
            int m1 = lo + (hi - lo) / 3, m2 = hi - (hi - lo) / 3;
            int v1 = r.at(m1);
            if (v1 == key) return m1;
            int v2 = r.at(m2);
            if (v2 == key) return m2;
            if (key < v1) hi = m1 - 1;
            else if (key > v2) lo = m2 + 1;
            else { lo = m1 + 1; hi = m2 - 1; }
        }
        return -1;
    }
    int lo = 0, hi = n - 1;
    if (which == 4) {                                   // exponential: double the range until the key fits
        if (n == 0) return -1;
        r.range(0, n - 1);
        if (r.at(0) == key) return 0;
        int i = 1;
        while (i < n && r.at(i) <= key) i *= 2;
        lo = i / 2;
        hi = i < n - 1 ? i : n - 1;
    }
    while (lo <= hi) {                                  // binary search
        r.range(lo, hi);
        int mid = (lo + hi) / 2, v = r.at(mid);
        if (v == key) return mid;
        if (v < key) lo = mid + 1; else hi = mid - 1;
    }
    return -1;
}

int findIn(int which, const Vec<int>& a, int key) { PlainLook r{a}; return findWith(which, r, a.size(), key); }

void searchJson(Json& j, int n, int spread, bool missing, unsigned seed) {
    Roll roll{seed * 2654435761u | 1};
    Vec<int> a;
    for (int i = 0; i < n; i++)                         // always sorted, never two the same
        a.push(spread ? 1 + 2 * i + roll(2) + (int)(3000 * std::pow(i / (n - 1.0), 4)) : 1 + 3 * i + roll(3));
    int key = a[roll(n)];
    if (missing) {
        key = a[n - 1] + 1;
        for (int k = roll(n - 1), tries = 0; tries < n; tries++, k = (k + 1) % (n - 1))
            if (a[k + 1] - a[k] >= 2) { key = a[k] + 1; break; }
    }
    j.open().put("key", key).name("values").list();
    for (int v : a) j.add(v);
    j.end().name("lanes").list();
    for (int s = 0; s < FINDS; s++) {
        RecordLook r{a, {}};
        int found = findWith(s, r, n, key);
        j.open().put("name", FIND_NAME[s]).put("found", found).name("looks").list();
        for (int v : r.log) j.add(v);
        j.end().close();
    }
    j.end().close();
}

const TimeTest TIME_TEST[TESTS] = {
    {"Sort a list", "Put n random numbers in order.", {"Bubble", "Selection", "Insertion", "Merge", "Quick", "Heap"}, {"n²", "n²", "n²", "n log n", "n log n", "n log n"}, 6, {8000, 8000, 16000, 256000, 256000, 256000}},
    {"More sorts", "Put n random numbers in order, with six more methods.", {"Shell", "Comb", "Cocktail", "Gnome", "Odd-even", "Radix"}, {"n√n", "n log n", "n²", "n²", "n²", "n"}, 6, {256000, 256000, 8000, 8000, 8000, 256000}},
    {"Find one number", "Look for one number among n.", {"One by one", "Binary search", "AVL tree", "Hash table"}, {"n", "log n", "log n", "1"}, 4, {256000, 256000, 256000, 256000}},
    {"Search a sorted list", "Look for one number in a sorted list of n.", {"One by one", "Binary", "Jump", "Interpolation", "Exponential", "Ternary"}, {"n", "log n", "√n", "log log n", "log n", "log n"}, 6, {256000, 256000, 256000, 256000, 256000, 256000}},
    {"Add sorted keys", "Add 1, 2, 3 ... n to an empty structure.", {"Plain search tree", "AVL tree", "Hash table"}, {"n²", "n log n", "n"}, 3, {8000, 256000, 256000}},
    {"Add at the front", "Put n numbers one by one at the front.", {"Array", "Linked list", "Deque (ring)"}, {"n²", "n", "n"}, 3, {64000, 256000, 256000}},
};

struct Plain { int key; Plain *left = nullptr, *right = nullptr; };     // a search tree that never balances

// One run can be shorter than the clock can see, so it is repeated until at least 6 ms have passed.
template <class F> static double timed(double (*clock)(), F once) {
    int times = 0;
    double from = clock(), gone;
    do { once(); times++; gone = clock() - from; } while (gone < 6 && times < 2000000);
    return gone / times;
}

static volatile int keep;                               // so that the compiler cannot skip the work

struct Link { int value; Link* next; };

double measure(int test, int line, int n, double (*clock)()) {
    Roll roll{(unsigned)n * 7919u | 1};
    if (test <= 1) {
        Vec<int> a;
        for (int i = 0; i < n; i++) a.push(roll(1 << 30));
        int sort = test == 1 ? line + 6 : line;
        return timed(clock, [&] { Vec<int> copy = a; PlainTape t{copy}; sortWith(sort, t); keep = copy[0]; });
    }
    if (test == 3) {
        Vec<int> a;
        for (int i = 0; i < n; i++) a.push(i * 2);
        PlainLook r{a};
        return timed(clock, [&] {                       // 64 searches at once, then divided
            int sum = 0;
            for (int k = 0; k < 64; k++) sum += findWith(line, r, n, roll(n) * 2);
            keep = sum;
        }) / 64;
    }
    if (test == 5) {
        return timed(clock, [&] {
            if (line == 0) {                            // every item moves one place to the right first
                Vec<int> a;
                a.reserve(n);
                for (int i = 0; i < n; i++) {
                    a.push(0);
                    for (int k = a.size() - 1; k > 0; k--) a[k] = a[k - 1];
                    a[0] = i;
                }
                keep = a[0];
            } else if (line == 1) {                     // a new node points at the old head
                Vec<Link> all;
                all.reserve(n);
                Link* head = nullptr;
                for (int i = 0; i < n; i++) { all.push(Link{i, head}); head = &all[i]; }
                keep = head->value;
            } else {                                    // a ring: the front moves one place back
                int cap = 1;
                while (cap < n) cap *= 2;
                Vec<int> ring;
                ring.resize(cap);
                int front = 0;
                for (int i = 0; i < n; i++) { front = (front - 1 + cap) & (cap - 1); ring[front] = i; }
                keep = ring[front];
            }
        });
    }
    if (test == 2) {
        Vec<int> a;
        AvlMap<int, int> tree;
        HashMap<int, int> table;
        for (int i = 0; i < n; i++) { a.push(i * 2); if (line == 2) tree.put(i * 2, i); if (line == 3) table[i * 2] = i; }
        // 64 searches at once, then divided
        return timed(clock, [&] {
            int sum = 0;
            for (int k = 0; k < 64; k++) {
                int want = roll(n) * 2;
                if (line == 0) { for (int i = 0; i < n; i++) if (a[i] == want) { sum += i; break; } }
                else if (line == 1) { int lo = 0, hi = n - 1; while (lo < hi) { int mid = (lo + hi) / 2; if (a[mid] < want) lo = mid + 1; else hi = mid; } sum += lo; }
                else if (line == 2) sum += tree.find(want)->value;
                else sum += *table.find(want);
            }
            keep = sum;
        }) / 64;
    }
    return timed(clock, [&] {
        if (line == 0) {
            Vec<Plain> all;
            all.reserve(n);
            for (int i = 0; i < n; i++) {
                all.push(Plain{i});
                Plain* at = &all[0];
                while (i) { if (i > at->key) { if (!at->right) { at->right = &all[i]; break; } at = at->right; } else at = at->left; }
            }
            keep = all[n - 1].key;
        } else if (line == 1) { AvlMap<int, int> t; for (int i = 0; i < n; i++) t.put(i, i); keep = t.size(); }
        else { HashMap<int, int> t; for (int i = 0; i < n; i++) t[i] = i; keep = t.size(); }
    });
}
