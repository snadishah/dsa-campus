// Every solution must pass its own test, the empty starter must fail, and typical
// mistakes must be found with a small example.
#include "../engine/learn/exercise.h"
#include "test.h"

static Str swapped(const Str& s, const char* a, const char* b) {
    int i = s.find(a);
    CHECK(i >= 0);
    return i < 0 ? s : s.sub(0, i) + b + s.sub(i + (int)strlen(a));
}
static const Exercise* find(const Vec<Exercise>& all, const char* id) { for (const Exercise& e : all) if (e.id == id) return &e; return nullptr; }

void testExercises() {
    printf("exercises\n");
    Vec<Exercise> all;
    for (int i = 0; i < EXERCISE_COUNT; i++) all.push(readExercise(EXERCISE_FILES[i].id, EXERCISE_FILES[i].source));
    for (const Exercise& e : all) {
        Verdict good = check(e, e.solution), empty = check(e, e.starter);
        if (!good.right) printf("  %s: the solution fails: %s %s\n", e.id.c(), good.why.c(), good.problem.text.c());
        if (empty.right || empty.problem.any()) printf("  %s: the starter: %s\n%s\n", e.id.c(), empty.problem.text.c(), e.starter.c());
        CHECK(good.right);
        CHECK(!empty.right && !empty.problem.any());
        CHECK(empty.calls.size() > 0 && empty.calls.size() <= 4 && !empty.why.empty());
        CHECK(!e.hint.empty() && !e.lesson.about.empty() && !e.topic.empty());
    }
    struct Bug { const char *id, *from, *to; int most; } bugs[] = {
        {"06-reverse-list", "Node* after = cur->next;\n        cur->next = prev;", "cur->next = prev;\n        Node* after = cur->next;", 3},
        {"05-remove-value", "delete old;\n        return;", "return;", 2},
        {"02-binary-search", "while (low <= high)", "while (low < high)", 2},
        {"04-add-tail", "if (head == nullptr) {\n        head = node;\n        return;\n    }", "", 1},
        {"09-tree-insert", "value < cur->data", "value > cur->data", 2},
        {"08-circular-queue", "front = (front + 1) % SIZE;", "front = front + 1;", 12},
        {"12-probing", "table[i] != 0 && tries < SIZE", "table[i] > 0 && tries < SIZE", 5},
        {"07-brackets", "return isEmpty();\n}\n\nint main", "return true;\n}\n\nint main", 1},
        {"11-heap-insert", "i > 0 && ", "i > 1 && ", 3},
        {"03-sort", "j > 0 && ", "j > 1 && ", 3},
    };
    for (const Bug& b : bugs) {
        const Exercise* e = find(all, b.id);
        CHECK(e);
        if (!e) continue;
        Verdict v = check(*e, swapped(e->solution, b.from, b.to));
        if (getenv("SHOW")) {
            printf("  %-18s", b.id);
            for (const Str& c : v.calls) printf(" %s", c.c());
            printf("\n      before: %s\n      should: %s\n      is:     %s\n      %s (step %d, line %d)\n", v.before.c(), v.should.c(), v.is.c(), v.why.c(), v.step, v.line);
        }
        CHECK(!v.right && v.calls.size() > 0 && v.calls.size() <= b.most && v.step >= 0 && !v.why.empty());
    }
}
