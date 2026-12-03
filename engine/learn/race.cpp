// race.cpp - see race.h
#include "race.h"
#include "../ds/avl.h"
#include "../ds/hashmap.h"
#include "../ds/sorts.h"

const char* const SORT_NAME[SORTS] = {"Bubble", "Selection", "Insertion", "Merge", "Quick", "Heap"};

struct Roll { unsigned s; int operator()(int n) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (int)(s % (unsigned)n); } };

void raceJson(Json& j, int n, int order, unsigned seed) {
    Roll roll{seed * 2654435761u | 1};
    Vec<int> a;
    for (int i = 0; i < n; i++) a.push(order == 3 ? 1 + roll(5) * (n - 1) / 4 : order == 2 ? n - i : i + 1);
    if (order == 0) for (int i = n - 1; i > 0; i--) std::swap(a[i], a[roll(i + 1)]);
    if (order == 1) for (int k = 0; k < n / 8 + 1; k++) { int i = roll(n - 2); std::swap(a[i], a[i + 2]); }
    j.open().name("start").list();
    for (int v : a) j.add(v);
    j.end().name("lanes").list();
    for (int s = 0; s < SORTS; s++) {
        RecordingTape t;
        t.a = a;
        sortWith(s, t);
        int compares = 0, moves = 0;
        j.open().put("name", SORT_NAME[s]).name("ops").list();
        for (const auto& o : t.ops) {
            if (o.kind == 'c') compares++; else moves += o.kind == 's' ? 2 : 1;
            j.add(o.kind == 'c' ? 0 : o.kind == 's' ? 1 : 2).add(o.i).add(o.j);
        }
        j.end().put("compares", compares).put("moves", moves).close();
    }
    j.end().close();
}

const TimeTest TIME_TEST[TESTS] = {
    {"Sort a list", "Put n random numbers in order.", {"Bubble", "Selection", "Insertion", "Merge", "Quick", "Heap"}, {"n²", "n²", "n²", "n log n", "n log n", "n log n"}, 6, {8000, 8000, 16000, 256000, 256000, 256000}},
    {"Find one number", "Look for one number among n.", {"One by one", "Binary search", "AVL tree", "Hash table"}, {"n", "log n", "log n", "1"}, 4, {256000, 256000, 256000, 256000}},
    {"Add sorted keys", "Add 1, 2, 3 ... n to an empty structure.", {"Plain search tree", "AVL tree", "Hash table"}, {"n²", "n log n", "n"}, 3, {8000, 256000, 256000}},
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

double measure(int test, int line, int n, double (*clock)()) {
    Roll roll{(unsigned)n * 7919u | 1};
    if (test == 0) {
        Vec<int> a;
        for (int i = 0; i < n; i++) a.push(roll(1 << 30));
        return timed(clock, [&] { Vec<int> copy = a; PlainTape t{copy}; sortWith(line, t); keep = copy[0]; });
    }
    if (test == 1) {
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
