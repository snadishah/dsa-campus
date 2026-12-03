// trace.cpp - "What does this print?" Each kind has a template. New numbers are
// filled in, the program is run on our own C++ machine, and whatever it prints
// is the right answer. The wrong answers come from common mistakes.
#include "bank.h"
#include "../ds/avl.h"

Trace makeTrace(int kind, unsigned seed) {
    unsigned s = seed * 2654435761u | 1;
    auto roll = [&](int lo, int hi) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return lo + (int)(s % (unsigned)(hi - lo + 1)); };
    Trace t;
    Vec<int> near;                                      // answers somebody could get by a small mistake
    int a = roll(2, 9), b = roll(2, 9), c = roll(2, 9);
    while (b == a) b = roll(2, 9);
    while (c == a || c == b) c = roll(2, 9);
    Str body, before;
    switch (kind) {
    case 0:
        body = text("    int a = ", a, ";\n    int b = ", b, ";\n    int* p = &a;\n    *p = *p + ", c, ";\n    p = &b;\n    *p = *p * 2;\n    cout << a;\n");
        t.explain = "`p` points at `a` first, so `a` grows. After `p = &b` the pointer looks at `b`, and `a` is left alone.";
        t.lesson = "lab";
        near.push(a); near.push((a + c) * 2); near.push(b * 2); near.push(a + c + 1);
        break;
    case 1:
        before = text("int s[10];\nint top = -1;\nvoid push(int x) { s[++top] = x; }\nint pop() { return s[top--]; }\n");
        body = text("    push(", a, ");\n    push(", b, ");\n    pop();\n    push(", c, ");\n    push(", a + 10, ");\n    pop();\n    cout << s[top];\n");
        t.explain = "The last one in is the first one out. Each `pop` takes away only the newest item.";
        t.lesson = "stack";
        near.push(a); near.push(b); near.push(a + 10); near.push(0);
        break;
    case 2:
        before = text("int f(int n) {\n    if (n <= 1) return ", a, ";\n    return n + f(n - 1);\n}\n");
        body = text("    cout << f(", b % 4 + 3, ");\n");
        t.explain = text("Each call waits for the next one until n is 1. That call returns ", a, ", and the waiting calls add their own n on the way back.");
        t.lesson = "recursion";
        { int n = b % 4 + 3; near.push(n * (n + 1) / 2); near.push(n * (n + 1) / 2 + a); near.push(n + a); near.push(a); }
        break;
    case 3:
        body = text("    int count = 0;\n    for (int i = 0; i < ", a, "; i++)\n        for (int j = i; j < ", a, "; j++)\n            count++;\n    cout << count;\n");
        t.explain = text("The inner loop runs ", a, " times, then one time less in each round: n(n + 1) / 2 in all. That is O(n²).");
        t.lesson = "sorting";
        near.push(a * a); near.push(a * (a - 1) / 2); near.push(2 * a); near.push(a * (a + 1) / 2 + a);
        break;
    case 4:
        before = "struct Node { int data; Node* next; };\n";
        body = text("    Node* head = new Node{", a, ", nullptr};\n    head = new Node{", b, ", head};\n    head = new Node{", c, ", head};\n    head->next = head->next->next;\n    cout << head->data << \" \" << head->next->data;\n");
        t.explain = text("Each new node goes to the front, so the list is ", c, ", ", b, ", ", a, ". Then the first node skips the second one, which is lost in memory.");
        t.lesson = "singly";
        t.wrong.push(text(c, " ", b)); t.wrong.push(text(a, " ", c)); t.wrong.push(text(b, " ", a)); t.wrong.push(text(a, " ", b));
        break;
    case 5: {
        int size = roll(5, 7), rear = size - 2;
        body = text("    int rear = ", rear, ";\n    for (int i = 0; i < ", a % 4 + 2, "; i++)\n        rear = (rear + 1) % ", size, ";\n    cout << rear;\n");
        t.explain = text("After index ", size - 1, " the remainder brings `rear` back to 0. That is how a circular queue uses its free places again.");
        t.lesson = "queue";
        int r = rear + a % 4 + 2;
        near.push(r); near.push(size); near.push((r + 1) % size); near.push(size - 1);
        break;
    }
    case 6:
        before = "void change(int x, int& y) {\n    x = x + 10;\n    y = y + 10;\n}\n";
        body = text("    int a = ", a, ";\n    int b = ", b, ";\n    change(a, b);\n    cout << a << \" \" << b;\n");
        t.explain = "`x` is a copy, so `a` does not change. `y` is a reference, which is another name for `b`.";
        t.lesson = "lab";
        t.wrong.push(text(a + 10, " ", b + 10)); t.wrong.push(text(a, " ", b)); t.wrong.push(text(a + 10, " ", b)); t.wrong.push(text(b, " ", a));
        break;
    default: {
        Vec<int> v;
        int x = roll(1, 4);
        for (int i = 0; i < 7; i++) { v.push(x); x += roll(1, 5); }
        Str list;
        for (int i = 0; i < 7; i++) list += text(i ? ", " : "", v[i]);
        int want = v[roll(0, 6)];
        body = text("    int a[7] = {", list, "};\n    int lo = 0, hi = 6, looks = 0;\n    while (lo <= hi) {\n        int mid = (lo + hi) / 2;\n        looks++;\n        if (a[mid] == ", want, ") break;\n        if (a[mid] < ", want, ") lo = mid + 1;\n        else hi = mid - 1;\n    }\n    cout << looks;\n");
        t.explain = "Follow `mid`: it starts at index 3, then goes to 1 or 5, then to an end. Seven items never need more than 3 looks.";
        t.lesson = "search";
        for (int i = 1; i <= 4; i++) near.push(i);
        near.push(7);
    }
    }
    t.code = text(before, before.empty() ? "" : "\n", "int main() {\n", body, "}\n");
    Vm vm;
    if (vm.load(text("#include <iostream>\nusing namespace std;\n", t.code))) vm.run("main()");
    t.answer = vm.output;
    for (int n : near) t.wrong.push(text(n));
    Vec<Str> good;                                      // three different wrong ones
    for (const Str& w : t.wrong) if (w != t.answer && good.indexOf(w) < 0 && good.size() < 3) good.push(w);
    for (int k = 1; good.size() < 3; k++) { Str w = text(atoi(t.answer.c()) + k); if (good.indexOf(w) < 0) good.push(w); }
    t.wrong = good;
    return t;
}
