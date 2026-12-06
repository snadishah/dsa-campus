// api.cpp - the only door between the screen and the engine. The screen calls
// these functions and gets text (JSON) back. Everything behind them is C++.
#include "campus/campus.h"
#include "learn/exercise.h"
#include "learn/practice.h"
#include "learn/race.h"
#include "picture/picture.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#define API extern "C" EMSCRIPTEN_KEEPALIVE
static double now() { return emscripten_get_now(); }
#else
#define API extern "C"
static double now() { return 0; }
#endif

static Str answer;                                      // the text that was sent last stays alive until the next call
static const char* send(const Json& j) { answer = j.str(); return answer.c(); }

static Str fileText(const char* id) {
    for (int i = 0; i < DATA_COUNT; i++) if (Str(DATA_FILES[i].id) == id) return DATA_FILES[i].source;
    return Str();
}
static Campus& campus() { static Campus c(fileText("campus"), fileText("places")); return c; }

// ---------------------------------------------------------------- the campus
static void outlines(Json& j, const char* name, const Vec<Outline>& all) {
    j.name(name).list();
    for (const Outline& o : all) {
        j.open().put("name", o.name);
        if (!o.kind.empty()) j.put("kind", o.kind);
        if (o.size) j.put("size", o.size);
        j.name("xz").list();
        for (double d : o.xz) j.add(d);
        j.end().close();
    }
    j.end();
}
API const char* api_campus() {
    Campus& c = campus();
    Json j;
    j.open().name("border").list();
    for (double d : c.border) j.add(d);
    j.end();
    outlines(j, "buildings", c.buildings);
    outlines(j, "roads", c.roads);
    outlines(j, "areas", c.areas);
    j.name("corners").list();
    for (int i = 0; i < c.cx.size(); i++) j.add(c.cx[i]).add(c.cz[i]);
    j.end().put("streets", c.streets.edges().size());
    j.name("places").list();
    for (const Place& p : c.places) {
        j.open().put("id", p.id).put("name", p.name).put("learn", p.learn).put("about", p.about).put("x", p.x).put("z", p.z).name("lessons").list();
        for (const Str& s : p.lessons) j.add(s);
        j.end().name("levels").list();
        for (int l : p.levels) j.add(l);
        j.end().close();
    }
    j.end().name("targets").list();
    for (const Campus::Target& t : c.targets) j.open().put("name", t.name).put("sub", t.sub).put("place", t.place).put("x", t.x).put("z", t.z).close();
    return send(j.end().close());
}
API const char* api_search(const char* typed) {
    Json j;
    j.list();
    for (int i : campus().search(typed)) j.add(i);
    return send(j.end());
}
API const char* api_route(double ax, double az, double bx, double bz, int how) {
    Campus& c = campus();
    Route r = c.route(c.nearest(ax, az), c.nearest(bx, bz), (Way)how);
    Json j;
    j.open().put("metres", r.metres).name("path").list();
    for (int v : r.path) j.add(v);
    j.end().name("seen").list();
    for (int i = 0; i < r.seen.size(); i++) j.add(r.seenFrom[i]).add(r.seen[i]);
    return send(j.end().close());
}

// ---------------------------------------------------------------- lessons
static Vm* vm;
static Lesson lesson;
static Problem problem;

static void machine(const Str& source) {                // compiles the source and runs its setup
    delete vm;
    vm = new Vm();
    problem.clear();
    if (!vm->load(source)) { problem = vm->problem; return; }
    for (int i = 0; i < lesson.quiet.size(); i++) vm->hushed[names.id(lesson.quiet[i])] = lesson.quietNote[i];
    if (!lesson.setup.empty() && vm->findFunc(lesson.setup.c()) && !vm->run(lesson.setup + "()", true)) problem = vm->problem;
}
static void problemJson(Json& j) { if (problem.any()) j.name("problem").open().put("line", problem.line).put("text", problem.text).close(); }

API const char* api_tokens(const char* source) {        // start, end, kind of every piece, to colour the code
    Json j;
    j.list();
    for (const Token& t : lex(source, true, nullptr, nullptr)) if (t.kind != T_END) j.add(t.start).add(t.end).add((int)t.kind);
    return send(j.end());
}
API const char* api_lesson(const char* id, const char* source) {        // source: empty, or the student's own version
    Str text0 = source;
    for (int i = 0; i < LESSON_COUNT && text0.empty(); i++) if (Str(LESSON_FILES[i].id) == id) text0 = LESSON_FILES[i].source;
    lesson = readLesson(id, text0);
    machine(text0);
    Json j;
    j.open().put("id", lesson.id).put("name", lesson.name).put("about", lesson.about).put("used", lesson.used).put("source", lesson.source);
    j.name("ops").list();
    for (const Op& o : lesson.ops) {
        j.open().put("label", o.label).put("func", o.func).put("cost", o.cost).put("hint", o.hint).name("params").list();
        for (const OpParam& p : o.params) j.open().put("name", p.name).put("value", p.value).flag("word", p.quoted).flag("letter", p.letter).close();
        j.end().close();
    }
    j.end().put("steps", vm->steps.size()).put("at", vm->at);
    problemJson(j);
    return send(j.close());
}
API const char* api_run(const char* call) {             // enqueue(60): adds steps after the step that is shown
    problem.clear();
    Json j;
    j.open();
    int from = vm->at;
    if (!vm->syn || vm->syn->problem.any()) { j.put("from", from).put("to", from); return send(j.close()); }
    bool ok = vm->run(call);
    if (!ok) problem = vm->problem;
    j.put("from", from).put("to", vm->steps.size() - 1).flag("ok", ok);
    problemJson(j);
    return send(j.close());
}
API const char* api_back(int step) {                    // forget everything after this step
    if (step < vm->steps.size()) vm->seek(step);
    return "";
}

static void variable(Json& j, int name, const Type* type, int addr, const Step& s) {
    const char* hot = "";
    int cells = type->cells();
    for (int i = s.touchFrom; i < s.touchTo; i++) if (vm->touches[i].addr >= addr && vm->touches[i].addr < addr + cells) { if (vm->touches[i].write) hot = "set"; else if (!*hot) hot = "now"; }
    Str v;
    if (type->scalar()) { const Cell& c = vm->mem.cells[addr]; v = c.kind == 'u' ? Str("not set yet") : vm->show(type, c); }
    else if (type->kind == K_ARRAY && type->elem->scalar()) {
        v = "{";
        for (int i = 0; i < type->len && i < 16; i++) { if (i) v += ", "; const Cell& c = vm->mem.cells[addr + i]; v += c.kind == 'u' ? Str("?") : vm->showPlain(type->elem, c); }
        v += type->len > 16 ? ", ...}" : "}";
    } else v = text(cells, " values");
    j.open().put("name", names.of(name)).put("type", typeName(type)).put("value", v).put("address", hexAddr(addr));
    if (*hot) j.put("look", hot);
    j.close();
}
API const char* api_look(int step) {                    // everything about one step
    if (!vm->steps.size()) return "{}";
    vm->seek(step < 0 ? 0 : step >= vm->steps.size() ? vm->steps.size() - 1 : step);
    const Step& s = vm->steps[vm->at];
    Json j;
    j.open().put("at", vm->at).put("steps", vm->steps.size()).put("line", s.line).put("note", s.note);
    if (s.truth >= 0) j.put("truth", s.truth).put("ask", s.ask);
    j.put("output", vm->output.sub(0, s.printed));
    j.name("frames").list();
    bool open = false;
    for (const Scope* c = s.scope; c; c = c->below) {   // newest function first
        if (!open) { j.open().name("vars").list(); open = true; }
        if (c->type) variable(j, c->name, c->type, c->addr, s);
        if (c->frame) { j.end().put("title", c->title).close(); open = false; }
    }
    if (open) j.end().put("title", "").close();
    j.end().name("globals").list();
    for (const Global& g : vm->globals) variable(j, g.name, g.type, g.addr, s);
    j.end().name("heap").list();
    Vec<char> reach = vm->reachable();
    int shown = 0;
    for (int b = vm->mem.blocks.size() - 1; b >= 0 && shown < 40; b--) {
        const Block& k = vm->mem.blocks[b];
        if (!k.live) continue;
        shown++;
        Str v;
        const Type* t = k.elem;
        auto one = [&](const Type* type, int addr) { const Cell& c = vm->mem.cells[addr]; return c.kind == 'u' ? Str("?") : vm->show(type, c); };
        if (t->kind == K_STRUCT && !k.array) {
            for (const Field& f : t->def->fields) {
                if (!v.empty()) v += ", ";
                v += names.of(f.name);
                v += ": ";
                if (f.type->scalar()) v += one(f.type, k.addr + f.offset); else { int used = 0; for (int i = 0; i < f.type->cells(); i++) if (vm->mem.cells[k.addr + f.offset + i].i) used++; v += text(used, " of ", f.type->cells(), " used"); }
            }
        } else for (int i = 0; i < k.count && i < 16 && t->scalar(); i++) { if (i) v += ", "; v += one(t, k.addr + i); }
        j.open().put("address", hexAddr(k.addr)).put("value", v);
        if (b < reach.size() && !reach[b]) j.flag("lost", true);
        for (int i = s.touchFrom; i < s.touchTo; i++) if (vm->touches[i].addr >= k.addr && vm->touches[i].addr < k.addr + k.cells) { j.put("look", "now"); break; }
        j.close();
    }
    j.end();
    Json campus, plain;                                 // written apart, then joined
    lessonPicture(*vm, lesson).write(campus);
    lessonPicture(*vm, lesson, true).write(plain);
    answer = j.str();
    answer += ",\"picture\":";
    answer += campus.str();
    answer += ",\"diagram\":";
    answer += plain.str();
    answer += '}';
    return answer.c();
}
API const char* api_lessons() {                         // names of all lessons, and the guided tours
    Json j;
    j.open().name("lessons").list();
    for (int i = 0; i < LESSON_COUNT; i++) { Lesson l = readLesson(LESSON_FILES[i].id, LESSON_FILES[i].source); j.open().put("id", l.id).put("name", l.name).put("about", l.about).put("used", l.used).close(); }
    j.end().put("tours", fileText("tours")).put("explain", fileText("explain")).name("levels").list();
    for (int i = 0; i < LEVELS; i++) j.open().put("name", LEVEL_INFO[i].name).put("structure", LEVEL_INFO[i].structure).put("goal", LEVEL_INFO[i].goal).put("learned", LEVEL_INFO[i].lesson_learned).put("counts", LEVEL_INFO[i].counts ? LEVEL_INFO[i].counts : "").put("place", LEVEL_INFO[i].place).close();
    j.end().name("order").list();                       // the order in which levels are best played, a topological sort
    for (int i : levelOrder()) j.add(i);
    return send(j.end().close());
}
API const char* api_source(const char* name) {          // our own C++, for "How it is built"
    for (int i = 0; i < SOURCE_COUNT; i++) if (Str(SOURCE_FILES[i].id) == name) return SOURCE_FILES[i].source;
    return "";
}

// ---------------------------------------------------------------- the game
static Game* game;
static int level, chosen;

static const char* gameJson() {
    Json j;
    j.open().put("say", game->say).flag("good", game->good).flag("won", game->won).flag("lost", game->lost).flag("waiting", game->waiting);
    j.put("yours", game->yours()).put("par", game->par).put("mistakes", game->mistakes).put("lives", LIVES).put("stars", game->stars()).put("chosen", chosen);
    if (level == TRAIL) { const TrailGame& g = *(TrailGame*)game; j.flag("loop", g.foundLoop()); }
    if (level == SEMESTER) j.put("semester", ((SemesterGame*)game)->semester);
    if (level == RADIO) j.put("message", ((RadioGame*)game)->message);
    if (level == LINES) {                                // the two people at the front, for the buttons
        const LinesGame& g = *(LinesGame*)game;
        if (g.runs.size() > 0 && g.a < g.runs[0].size()) j.put("left", g.runs[0][g.a]);
        if (g.runs.size() > 1 && g.b < g.runs[1].size()) j.put("right", g.runs[1][g.b]);
    }
    j.name("picture");
    Json p;
    gamePicture(level, *game, chosen).write(p);
    answer = j.str();
    answer += p.str();
    answer += '}';
    return answer.c();
}
API const char* api_play(int which, int seed) {
    delete game;
    level = which;
    chosen = -1;
    game = newGame(which, (unsigned)seed * 7919u + 1);
    return gameJson();
}
API const char* api_act(int a) {                        // a move by the player
    if (game->won || game->lost || game->waiting) return gameJson();
    switch (level) {
        case EXAM: ((ExamGame*)game)->look(a); break;
        case PLATES: if (a == 0) ((PlatesGame*)game)->park(); else ((PlatesGame*)game)->leave(); break;
        case TRAIL: if (a == 5) ((TrailGame*)game)->loop(); else if (a < 5) ((TrailGame*)game)->act((TrailGame::Do)a); break;
        case LINES: ((LinesGame*)game)->take(a); break;
        case BOOKS: ((BooksGame*)game)->go(a == 1); break;
        case SHELVES: {
            ShelvesGame& g = *(ShelvesGame*)game;
            if (a >= 1000) {
                if (chosen >= 0) g.rotate(chosen, a == 1001);
                else { g.good = false; g.say = "First click the book you want to turn, then press Rotate."; }
                chosen = -1;
            } else if (a >= 0 && a < g.tree.size()) {
                chosen = chosen == a ? -1 : a;
                g.good = true;
                int b = g.balance(a);
                g.say = chosen < 0 ? Str("No book is chosen now.")
                                   : text("Book ", g.tree[a].key, " is chosen. ", b > 1 ? "It leans to the left." : b < -1 ? "It leans to the right." : "It does not lean much itself.", " Now press Rotate left or Rotate right.");
            }
            break;
        }
        case WARD: ((WardGame*)game)->swapUp(a); break;
        case PARKING: ((ParkingGame*)game)->pick(a); break;
        case SEMESTER: if (a >= 1000) ((SemesterGame*)game)->endSemester(); else ((SemesterGame*)game)->pick(a); break;
        case POWER: if (a >= 1000) ((PowerGame*)game)->switchOn(); else ((PowerGame*)game)->toggle(a); break;
        case SHUTTLE: ((ShuttleGame*)game)->settle(a); break;
        case RADIO: {
            RadioGame& g = *(RadioGame*)game;
            if (a < 0 || a >= g.piles.size()) break;
            if (chosen < 0) { chosen = a; g.good = true; g.say = text("The pile of ", g.nodes[g.piles[a]].weight, " is chosen. Now click the pile to join it with."); }
            else if (chosen == a) { chosen = -1; g.good = true; g.say = "Not chosen any more. Click two piles to join them."; }
            else { int b = chosen; chosen = -1; g.join(b, a); }
            break;
        }
    }
    return gameJson();
}
API const char* api_proceed() { if (game->waiting) game->proceed(); return gameJson(); }
API const char* api_help() { if (!game->won && !game->lost) { if (game->waiting) game->proceed(); else { game->helped++; game->play(); } chosen = -1; } return gameJson(); }

// ---------------------------------------------------------------- viva practice
static Practice& practice(unsigned seed = 1) { static Practice p(seed); return p; }
API const char* api_viva(int seed, const char* saved) {
    Practice& p = practice((unsigned)seed);
    if (*saved) p.load(saved);
    Json j;
    j.open().name("topics").list();
    for (int t = 0; t < TOPICS; t++) {
        int all = 0, known = 0;
        for (int i = 0; i < p.total(); i++) if (p.topicOf(i) == t) { all++; if (p.box(i) >= 2) known++; }
        j.open().put("name", Practice::TOPIC[t]).put("all", all).put("known", known).close();
    }
    j.end().name("waiting").list();
    int ids[7], n = p.waiting(ids, 7);
    for (int i = 0; i < n; i++) j.add(ids[i]);
    return send(j.end().put("save", p.save()).close());
}
API const char* api_question(int topic) {
    Practice& p = practice();
    p.next(topic);
    Json j;
    j.open().put("topic", p.now.topic).put("prompt", p.now.prompt).put("code", p.now.code).put("explain", p.now.explain).put("lesson", p.now.lesson).put("source", p.now.source).put("right", p.now.right).name("options").list();
    for (const Str& o : p.now.options) j.add(o);
    return send(j.end().close());
}
API int api_answer(int option) { return practice().answer(option); }

// ---------------------------------------------------------------- race and timing
// ---------------------------------------------------------------- exercises
API const char* api_exercises() {
    Json j;
    j.list();
    for (int i = 0; i < EXERCISE_COUNT; i++) {
        Exercise e = readExercise(EXERCISE_FILES[i].id, EXERCISE_FILES[i].source);
        j.open().put("id", e.id).put("name", e.lesson.name).put("task", e.lesson.about).put("lesson", e.topic).put("level", e.level);
        j.put("hint", e.hint).put("starter", e.starter).put("solution", e.solution).close();
    }
    return send(j.end());
}
API const char* api_check(const char* id, const char* code) {
    Json j;
    for (int i = 0; i < EXERCISE_COUNT; i++) if (Str(EXERCISE_FILES[i].id) == id) {
        Verdict v = check(readExercise(id, EXERCISE_FILES[i].source), code);
        j.open().flag("right", v.right).put("tests", v.tests);
        if (v.problem.any()) j.name("problem").open().put("line", v.problem.line).put("text", v.problem.text).close();
        j.name("calls").list();
        for (const Str& c : v.calls) j.add(c);
        j.end().put("before", v.before).put("should", v.should).put("is", v.is).put("why", v.why).put("step", v.step).put("line", v.line).close();
    }
    return send(j);
}
API const char* api_race(int n, int order, int seed, int lanes) { Json j; raceJson(j, n, order, (unsigned)seed, lanes); return send(j); }
API const char* api_hunt(int n, int spread, int missing, int seed) { Json j; searchJson(j, n, spread, missing != 0, (unsigned)seed); return send(j); }
API const char* api_tests() {
    Json j;
    j.list();
    for (const TimeTest& t : TIME_TEST) {
        j.open().put("name", t.name).put("about", t.about).name("lines").list();
        for (int i = 0; i < t.lines; i++) j.open().put("name", t.line[i]).put("grows", t.grows[i]).put("most", t.most[i]).close();
        j.end().close();
    }
    return send(j.end());
}
API double api_measure(int test, int line, int n) { return measure(test, line, n, now); }
