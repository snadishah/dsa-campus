// The map, the tours, the pictures and the viva scheduler, tested through the
// same door that the screen uses.
#include "../engine/campus/campus.h"
#include "../engine/learn/practice.h"
#include "../engine/picture/picture.h"
#include "test.h"

extern "C" {
const char* api_campus();
const char* api_lesson(const char*, const char*);
const char* api_run(const char*);
const char* api_look(int);
const char* api_play(int, int);
const char* api_help();
}

static Str dataFile(const char* id) {
    for (int i = 0; i < DATA_COUNT; i++) if (Str(DATA_FILES[i].id) == id) return DATA_FILES[i].source;
    return Str();
}
static bool goodPicture(const Picture& p, const char* where) {      // every id once, every number sane
    HashMap<Str, int> seen;
    for (const Item& i : p.items) {
        if (seen.has(i.id)) { printf("  %s: two things are called %s\n", where, i.id.c()); return false; }
        seen[i.id] = 1;
        if (!(std::fabs(i.x) < 60 && std::fabs(i.z) < 60 && i.y >= 0 && i.y < 12)) { printf("  %s: %s is at %g %g %g\n", where, i.id.c(), i.x, i.y, i.z); return false; }
    }
    HashMap<Str, int> links;
    for (const Link& l : p.links) { if (links.has(l.id)) { printf("  %s: two links are called %s\n", where, l.id.c()); return false; } links[l.id] = 1; }
    return true;
}

// in the diagram no two things of the same kind lie on each other
static bool apart(const Picture& p, const char* where) {
    for (int a = 0; a < p.items.size(); a++) for (int b = 0; b < a; b++) {
        const Item &i = p.items[a], &j = p.items[b];
        double wide = i.kind == "box" ? 1.7 : i.kind == "box2" ? 2.1 : i.kind == "node" ? 0.84 : i.kind == "cell" || i.kind == "slot" ? 1.04 : 0;
        if (wide > 0 && i.kind == j.kind && std::fabs(i.x - j.x) < wide - 0.02 && std::fabs(i.z - j.z) < 0.8) { printf("  %s: %s lies on %s (%g %g, %g %g)\n", where, i.id.c(), j.id.c(), i.x, i.z, j.x, j.z); return false; }
    }
    return true;
}

void testCampus() {
    printf("campus\n");
    Campus c(dataFile("campus"), dataFile("places"));
    CHECK(c.places.size() == 16 && c.streets.size() > 1000 && c.buildings.size() > 150);
    for (const Place& a : c.places)
        for (const Place& b : c.places) {
            int from = c.nearest(a.x, a.z), to = c.nearest(b.x, b.z);
            CHECK(std::hypot(c.cx[from] - a.x, c.cz[from] - a.z) < 130);
            Route d = c.route(from, to, DIJKSTRA), s = c.route(from, to, ASTAR), h = c.route(from, to, BREADTH);
            CHECK(!d.path.empty() && std::fabs(d.metres - s.metres) < 1);           // A* finds the same length ...
            CHECK(s.seen.size() <= d.seen.size());                                  // ... and looks at fewer crossings
            CHECK(h.path.size() <= d.path.size() && h.metres >= d.metres - 1);      // BFS: fewest crossings, not fewest metres
        }
    auto finds = [&](const char* typed, const char* name) { Vec<int> f = c.search(typed); return !f.empty() && c.targets[f[0]].name == name; };
    CHECK(finds("lib", "Central Library"));
    CHECK(finds("queue", "C2 Cafe"));
    CHECK(finds("CAFE", "C2 Cafe"));
    CHECK(finds("libary", "Central Library"));                                      // spelling mistakes
    CHECK(finds("stak", "C1 Cafe"));
    CHECK(c.search("xyzxyz").empty());
}

void testTours() {
    printf("tours\n");
    Str id;
    Lesson lesson;
    Vm* vm = nullptr;
    int steps = 0;
    for (const Str& line : split(dataFile("tours"), '\n')) {
        if (line.empty() || line[0] == '#') continue;
        if (line[0] == '@') {
            id = line.sub(1);
            delete vm;
            vm = nullptr;
            for (int i = 0; i < LESSON_COUNT; i++) if (id == LESSON_FILES[i].id) {
                lesson = readLesson(id, LESSON_FILES[i].source);
                vm = new Vm();
                CHECK(vm->load(lesson.source));
                for (const Str& q : lesson.quiet) vm->hushed[names.id(q)] = "";
                if (!lesson.setup.empty()) vm->run(lesson.setup + "()", true);
            }
            CHECK(vm != nullptr);
            continue;
        }
        steps++;
        if (line[0] != '>' || !vm) continue;
        int bar = line.find(" | ");
        Str call = trim(line.sub(1, bar - 1));
        if (getenv("SHOW")) printf("%s %s\n", id.c(), call.c());
        int from = vm->at;
        bool ok = vm->run(call);
        if (!ok) printf("  %s: %s line %d: %s\n", id.c(), call.c(), vm->problem.line, vm->problem.text.c());
        CHECK(ok && bar > 0);
        int step = (vm->steps.size() - from) / 60 + 1;
        for (int i = from; i < vm->steps.size(); i += step) {
            vm->seek(i);
            Picture flat = lessonPicture(*vm, lesson, true);
            CHECK(goodPicture(lessonPicture(*vm, lesson), id.c()) && goodPicture(flat, id.c()) && apart(flat, id.c()));
        }
        vm->seek(vm->steps.size() - 1);
    }
    CHECK(steps > 90);
    delete vm;
}

void testPictures() {
    printf("pictures\n");
    for (int level = 0; level < LEVELS; level++)
        for (unsigned seed = 1; seed < 12; seed++) {
            Game* g = newGame(level, seed);
            for (int k = 0; k < 400 && !g->won; k++) { CHECK(goodPicture(gamePicture(level, *g, -1), LEVEL_INFO[level].name)); g->step(); }
            CHECK(goodPicture(gamePicture(level, *g, 0), LEVEL_INFO[level].name));
            delete g;
        }
    // the door that the screen uses
    CHECK(Str(api_campus()).find("Central Library") > 0);
    CHECK(Str(api_lesson("queue", "")).find("Student joins") > 0);
    CHECK(Str(api_run("enqueue(60)")).find("\"ok\":true") > 0);
    CHECK(Str(api_look(3)).find("\"picture\":{") > 0);
    CHECK(Str(api_lesson("queue", "int main( {")).find("\"problem\"") > 0);
    CHECK(Str(api_play(0, 4)).find("\"say\"") > 0 && Str(api_help()).find("\"won\"") > 0);
}

void testPractice() {
    printf("practice\n");
    Practice p(7);
    HashMap<int, int> had;
    for (int i = 0; i < 20; i++) { p.next(-1); CHECK(p.now.id >= 0 && !had.has(p.now.id)); had[p.now.id] = 1; CHECK(!p.now.options[3].empty()); CHECK(p.answer(p.now.right)); }
    p.next(-1);
    int bad = p.now.id, after = 0;
    CHECK(!p.answer((p.now.right + 1) % 4));
    do { p.next(-1); p.answer(p.now.right); after++; } while (p.now.id != bad && after < 200);
    CHECK(after < 90);                                                              // a wrong answer comes back
    Str s = p.save();
    Practice q(3);
    q.load(s);
    CHECK(q.save() == s);
    q.load("nonsense");
    CHECK(q.save() == s);
    for (int t = 0; t < TOPICS; t++) { q.next(t); CHECK(q.topicOf(q.now.id) == t); q.answer(0); }
}
