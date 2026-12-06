// rules.cpp - see rules.h
#include "rules.h"
#include <cmath>

const LevelInfo LEVEL_INFO[LEVELS] = {
    {"Find the paper", "Binary search", "search", "The papers are in order of roll number, face down. Find the one you need in as few looks as you can.",
     "Each look in the middle throws away half of what is left. 63 papers need at most 6 looks, and a million need only 20.", "looks", "exam", {-1, -1}},
    {"Serve the plates", "Stack", "stack", "Plates must go out in order: 1, 2, 3. You have one pile to keep plates on, and you can only take its top plate.",
     "The pile is a stack: last in, first out. You checked the top before every move, which is exactly what the code does.", nullptr, "c1", {-1, -1}},
    {"Turn the trail around", "Linked list", "singly", "Turn every arrow so that the trail runs backwards. Do not let go of a sign: nothing can find it again.",
     "Save the next sign, turn the arrow, then move both hands forward. Those four lines, repeated, reverse a list of any length.", nullptr, "trail", {-1, -1}},
    {"Two lines become one", "Merge sort", "sorting", "Each line already stands from short to tall. Keep calling the shorter person at the front until there is one line.",
     "You only ever looked at the two front people. That is why merging n people takes at most n - 1 looks.", nullptr, "ground", {EXAM, -1}},
    {"Where does this book go?", "Search tree", "bst", "Every new book starts at the top. Smaller number: go left. Bigger number: go right. Stop at an empty place.",
     "A book never asks the whole library, only the books on its own path. Searching walks the very same path.", nullptr, "library", {EXAM, TRAIL}},
    {"Keep the shelves level", "AVL tree", "avl", "A new book makes the tree lean. Choose the leaning book and rotate until everything is level again.",
     "One or two rotations always repair an AVL tree, so it never grows tall and every search stays quick.", "rotations", "library", {BOOKS, -1}},
    {"Who is next, doctor?", "Heap", "heap", "Nobody may stand under a less serious patient. Click a patient to swap with the one above.",
     "Climbing or sinking follows one path, so even with a thousand patients it takes at most 10 swaps.", "swaps", "medical", {BOOKS, PLATES}},
    {"Park the cars", "Hash table", "probing", "The bay is the number plate % 11. If it is taken, use the next free bay to the right, and wrap around.",
     "You went almost straight to the right bay every time, without looking at all the cars. That is why hashing is O(1) on average.", nullptr, "parking", {TRAIL, -1}},
    {"Plan your degree", "Topological sort", "topo", "Take up to 2 courses each semester, but only when the courses they need are finished. Graduate as soon as you can.",
     "Courses with nothing left to wait for are ready. Taking the ones that the longest chain depends on first saves a semester.", "semesters", "admin", {PLATES, -1}},
    {"Light up the campus", "Minimum spanning tree", "spanning", "Lay cables so that every building has power, for the lowest total cost.",
     "Cheapest cable first, and skip any that would close a loop. This rule is called Kruskal's algorithm, and it always gives the best answer.", "cost", "energy", {SEMESTER, WARD}},
    {"Drive the shuttle", "Dijkstra", "dijkstra", "Finish the stops one by one, always the nearest one that is left. The numbers show the best time known so far.",
     "The nearest stop that is left can never get a shorter way later, so its number is final. That is the whole idea of Dijkstra.", nullptr, "shuttle", {SEMESTER, WARD}},
    {"Send it in fewer bits", "Huffman coding", "huffman", "Join two piles at a time until one tree is left. Letters deep in the tree cost more bits, so who should be deep?",
     "Always join the two lightest piles. ZIP files and JPEG pictures use the same idea to become smaller.", "bits", "rimms", {SHELVES, WARD}},
};

const Graph& levelGraph() {
    static Graph g(LEVELS, true);
    if (g.edges().empty()) for (int i = 0; i < LEVELS; i++) for (int n : LEVEL_INFO[i].needs) if (n >= 0) g.addEdge(n, i);
    return g;
}
const Vec<int>& levelOrder() {
    static Vec<int> order = levelGraph().topoOrder();
    return order;
}

static int logLooks(int n) { int k = 0; while ((1 << k) <= n) k++; return k; }     // the worst case of binary search

// ---------------------------------------------------------------- 1
ExamGame::ExamGame(unsigned seed) : dice(seed) { deal(); }
void ExamGame::deal() {
    int n = round == 0 ? 15 : 63;
    length.clear();
    open.clear();
    int at = 10 + dice.roll(6);
    for (int i = 0; i < n; i++) { length.push(at); open.push(0); at += 1 + dice.roll(round == 0 ? 9 : 4); }
    // not too close to the middle, or one lucky look would end it
    int i = dice.roll(n);
    while (i % ((n + 1) / 4) == (n + 1) / 4 - 1) i = dice.roll(n);
    target = length[i];
    lo = 0; hi = n - 1;
    looks = 0;
    best = logLooks(n);
    par += best;
    right(text("Find roll number ", target, "."));
}
void ExamGame::proceed() { waiting = false; round = 1; deal(); }
void ExamGame::look(int i) {
    if (won || lost || waiting || i < 0 || i >= length.size() || open[i]) return;
    open[i] = 1;
    looks++;
    moves++;
    if (length[i] == target) {
        moves -= looks < best ? looks - best : 0;       // luck does not count for or against you
        if (round == 0) { waiting = true; right(text("Found in ", looks, looks == 1 ? " look." : " looks.", " Now a bigger hall, with 63 papers.")); }
        else { won = true; right(text("Found in ", looks, " looks.")); }
        return;
    }
    if (i < lo || i > hi) { good = false; say = text("That is ", length[i], ". You already knew it could not be there."); }
    else {
        int before = hi - lo + 1;
        if (length[i] < target) lo = i + 1; else hi = i - 1;
        right(text(length[i], length[i] < target ? " is too small. " : " is too big. ", before - (hi - lo + 1), " papers are out, ", hi - lo + 1, " left."));
        if ((hi - lo + 1) * 3 > before * 2) good = false;       // threw away very little
    }
    if (looks >= best + 5) lost = true;
}

// ---------------------------------------------------------------- 2
PlatesGame::PlatesGame(unsigned seed) {
    // Play the yard backwards with random choices: that gives an order that can be solved.
    Dice dice(seed);
    const int n = 9;
    Vec<int> order;
    Stack<int> pile;
    int nextIn = n;                                     // departures reversed: n, n-1, ... 1
    while (order.size() < n) {
        bool in = nextIn > 0 && (pile.empty() || dice.roll(100) < 58);
        if (in) pile.push(nextIn--); else order.push(pile.pop());
    }
    coming = order;                                     // last one is first in line
    par = 2 * n;
    right("Plate 1 must go out first.");
}
void PlatesGame::park() {
    if (won || lost || waiting || coming.empty()) return;
    int w = coming.back();
    if (!pile.empty() && pile.top() < w) { wrong(text("Plate ", pile.top(), " would be stuck under ", w, ", and it must go out first.")); return; }
    pile.push(coming.pop());
    moves++;
    right(text("Plate ", w, " is on top of the pile."));
}
void PlatesGame::leave() {
    if (won || lost || waiting) return;
    int want = gone.size() + 1;
    if (pile.empty()) { wrong("The pile is empty. Popping an empty stack is called underflow."); return; }
    if (pile.top() != want) { wrong(text("Plate ", pile.top(), " is on top, but ", want, " must go out now.")); return; }
    gone.push(pile.pop());
    moves++;
    right(text("Plate ", want, " is served."));
    if (gone.size() == 9) won = true;
}

// ---------------------------------------------------------------- 3
TrailGame::TrailGame(unsigned) {
    for (int i = 0; i < N; i++) next[i] = i + 1 < N ? i + 1 : -1;
    par = 4 * 2 + 1;                                    // find the loop in two rounds, then finish
    right("cur is at the head and prev is null.");
}
Vec<char> TrailGame::held() const {                     // which nodes can still be reached from a variable?
    Vec<char> seen;
    for (int i = 0; i < N; i++) seen.push(0);
    int start[] = {head, prev, cur, aheadSet ? ahead : -1};
    for (int s : start) for (int n = s; n >= 0 && !seen[n]; n = next[n]) seen[n] = 1;
    return seen;
}
void TrailGame::act(Do what) {
    if (won || lost || waiting) return;
    TrailGame before = *this;
    lostNode = -1;
    moves++;
    Str done;
    switch (what) {
        case SAVE:
            if (cur < 0) { *this = before; wrong("cur is null, so it has no next. The list is finished."); return; }
            ahead = next[cur]; aheadSet = true;
            done = ahead < 0 ? Str("next is null: this is the last node.") : text("next remembers node ", ahead + 1, ".");
            break;
        case TURN:
            if (cur < 0) { *this = before; wrong("cur is null. Reading cur->next would crash the program."); return; }
            next[cur] = prev;
            done = prev < 0 ? text("Node ", cur + 1, " now points at null.") : text("Node ", cur + 1, " now points back at node ", prev + 1, ".");
            break;
        case STEP_PREV: prev = cur; done = prev < 0 ? Str("prev is null.") : text("prev is at node ", prev + 1, "."); break;
        case STEP_CUR:
            if (!aheadSet) { *this = before; wrong("next has no value yet. Save something in it first."); return; }
            cur = ahead;
            done = cur < 0 ? Str("cur is null. Every node has been turned.") : text("cur is at node ", cur + 1, ".");
            break;
        case FINISH: head = prev; done = head < 0 ? Str("head is null.") : text("head is at node ", head + 1, "."); break;
    }
    Vec<char> ok = held();
    for (int i = 0; i < N; i++)
        if (!ok[i]) {                                   // put everything back, but count it
            int gone = i;
            int m = before.mistakes;
            *this = before;
            mistakes = m;
            lostNode = gone;
            wrong(text("Sign ", gone + 1, " would be lost. Nothing points at it any more, so nobody could find it again."));
            return;
        }
    history.push(what);
    right(done);
    bool turned = head == N - 1;
    for (int i = 0; i < N; i++) if (next[i] != i - 1) turned = false;
    if (turned) { won = true; say = "The whole list runs backwards."; }
}
bool TrailGame::foundLoop() const {
    int n = history.size();
    if (n < 8 || cur < 0) return false;
    for (int i = 0; i < 8; i++) if (history[n - 8 + i] != i % 4) return false;
    return true;
}
void TrailGame::loop() {
    if (!foundLoop()) return;
    while (cur >= 0) { int after = next[cur]; next[cur] = prev; prev = cur; cur = after; ahead = after; }
    right("while (cur) repeated your four lines until cur was null. One thing is left: where should head point?");
}

// ---------------------------------------------------------------- 4
LinesGame::LinesGame(unsigned seed) {
    Dice dice(seed);
    AvlMap<int, int> used;                              // all numbers different
    for (int r = 0; r < 4; r++) {
        AvlMap<int, int> run;
        while (run.size() < (r < 2 ? 2 : 3)) { int v = 2 + dice.roll(97); if (!used.find(v)) { used.put(v, 1); run.put(v, 1); } }
        Vec<int> sorted;
        for (auto* n : run.inOrder()) sorted.push(n->key);
        runs.push(sorted);
    }
    right("Who is shorter at the front?");
}
void LinesGame::take(int side) {
    if (won || lost || waiting) return;
    const Vec<int>&x = runs[0], &y = runs[1];
    int vx = x[a], vy = y[b], v = side ? vy : vx, other = side ? vx : vy;
    if (v > other) { wrong(text(v, " is taller than ", other, ". The shorter one goes first.")); return; }
    if (side) b++; else a++;
    moves++;
    out.push(v);
    right(text(v, v == other ? " = " : " < ", other, ", so ", v, " goes first."));
    if (a == x.size() || b == y.size()) close();
}
void LinesGame::close() {                             // one line is empty: the rest walks over without any looks
    const Vec<int>&x = runs[0], &y = runs[1];
    int rest = x.size() - a + y.size() - b;
    while (a < x.size()) out.push(x[a++]);
    while (b < y.size()) out.push(y[b++]);
    waiting = true;
    right(text("One line is empty, so the other ", rest == 1 ? "person just walks over." : "people just walk over."));
}
void LinesGame::proceed() {
    waiting = false;
    runs.removeAt(0);
    runs.removeAt(0);
    runs.push(out);
    par = moves;
    if (runs.size() == 1) { won = true; right(text("One sorted line, with only ", moves, " looks.")); return; }
    out.clear();
    a = b = 0;
    right("The next two lines. Who is shorter at the front?");
}

// ---------------------------------------------------------------- 5
BooksGame::BooksGame(unsigned seed) {
    Dice dice(seed);
    AvlMap<int, int> used;
    tree.push(Node{50});
    used.put(50, 1);
    int wanted[] = {25, 75, 12, 38, 62, 88, 44, 69, 31};
    for (int w : wanted) {                              // random keys near these, so the tree stays a good size
        int k = w + dice.roll(9) - 4;
        while (used.find(k)) k++;
        used.put(k, 1);
        keys.push(k);
    }
    right(text("Where does ", key(), " go? Compare it with ", tree[0].key, "."));
}
void BooksGame::go(bool toRight) {
    if (won || lost || waiting) return;
    int k = key(), here = tree[at].key;
    if ((k > here) != toRight) { wrong(text(k, k > here ? " is bigger than " : " is smaller than ", here, ", so it goes ", k > here ? "right." : "left.")); return; }
    moves++;
    int& link = toRight ? tree[at].right : tree[at].left;
    if (link >= 0) { at = link; right(text("Now compare ", k, " with ", tree[at].key, ".")); return; }
    link = tree.size();
    tree.push(Node{k});
    at = 0;
    if (++dealt == keys.size()) { won = true; right("Every book is in its place."); return; }
    right(text("An empty place: ", k, " stays here now. Next book: ", key(), "."));
}

// ---------------------------------------------------------------- 6
ShelvesGame::ShelvesGame(unsigned seed) {
    static const int PLANS[3][9] = {{30, 20, 10, 40, 50, 45, 60, 5, 7}, {50, 60, 70, 40, 30, 35, 20, 80, 75}, {40, 20, 30, 60, 50, 70, 80, 10, 15}};
    AvlMap<int, int> real;
    for (int k : PLANS[seed % 3]) { keys.push(k); real.put(k, 1); }
    par = (int)real.rotations;
    nextKey();
}
bool ShelvesGame::level() const {
    for (int i = 0; i < tree.size(); i++) if (abs(balance(i)) > 1) return false;
    return true;
}
void ShelvesGame::nextKey() {
    if (dealt == keys.size()) { won = true; right(text("All ", keys.size(), " books are in and the tree is level.")); return; }
    int k = keys[dealt++];
    int* link = &root;
    while (*link >= 0) link = k < tree[*link].key ? &tree[*link].left : &tree[*link].right;
    *link = tree.size();
    tree.push(Node{k});
    waiting = level();
    right(waiting ? text(k, " arrives. Still level.") : text(k, " arrives and the tree leans. Click a leaning book, then rotate."));
}
void ShelvesGame::rotate(int n, bool toRight) {
    if (won || lost || waiting || n < 0 || n >= tree.size()) return;
    int child = toRight ? tree[n].left : tree[n].right;
    if (child < 0) { good = false; say = text(tree[n].key, " has no ", toRight ? "left" : "right", " child that could take its place."); return; }
    int* link = &root;
    while (*link != n) link = tree[n].key < tree[*link].key ? &tree[*link].left : &tree[*link].right;
    if (toRight) { tree[n].left = tree[child].right; tree[child].right = n; }
    else { tree[n].right = tree[child].left; tree[child].left = n; }
    *link = child;
    moves++;
    if (level()) { waiting = true; right(text(tree[child].key, " came up and everything is level again.")); }
    else { right(text(tree[child].key, " moved up, ", tree[n].key, " moved down. Something still leans.")); }
    if (moves >= par + 7) lost = true;
}

// ---------------------------------------------------------------- 7
struct Urgent { int v; bool operator<(const Urgent& o) const { return v > o.v; } };
WardGame::WardGame(unsigned seed) {
    Dice dice(seed);
    AvlMap<int, int> used;
    auto fresh = [&](int lo, int hi) { int v; do v = lo + dice.roll(hi - lo); while (used.find(v)); used.put(v, 1); return v; };
    for (int i = 0; i < 4; i++) plan.push(fresh(10, 60));
    plan.push(fresh(80, 99));
    plan.push(0);
    plan.push(fresh(50, 80));
    plan.push(fresh(30, 99));
    plan.push(0);
    plan.push(0);
    MinHeap<Urgent> real;
    for (int p : plan) if (p) real.push(Urgent{p}); else real.pop();
    par = (int)real.swaps;
    nextEvent();
}
bool WardGame::valid() const {
    for (int i = 1; i < heap.size(); i++) if (heap[i] > heap[(i - 1) / 2]) return false;
    return true;
}
void WardGame::nextEvent() {
    taken = 0;
    if (done == plan.size()) { won = true; right("Everyone was seen in the right order."); return; }
    int p = plan[done++];
    if (p) {
        heap.push(p);
        sinking = false;
        waiting = valid();
        right(text("A patient with number ", p, " arrives at the end of the tree. ", waiting ? "That place is fine." : "Too low! Move them up."));
        return;
    }
    taken = heap[0];
    int last = heap.pop();
    if (!heap.empty()) heap[0] = last;
    sinking = true;
    waiting = valid();
    right(text("The doctor sees ", taken, ". The last patient, ", last, ", fills the gap at the top. ", waiting ? "That is fine." : "Who should really be there?"));
}
void WardGame::swapUp(int i) {
    if (won || lost || waiting || i < 0 || i >= heap.size()) return;
    if (i == 0) { good = false; say = text(heap[0], " is already at the top. Click a patient who should move up."); return; }
    int p = (i - 1) / 2;
    if (heap[i] < heap[p]) { good = false; say = text(heap[i], " is less serious than ", heap[p], " above. No need to swap those two."); return; }
    std::swap(heap[i], heap[p]);
    moves++;
    right(text(heap[p], " moves up, ", heap[i], " moves down."));
    if (valid()) { waiting = true; say = text(heap[p], " moves up, and everyone is in order again."); }
    else if (sinking) { int sib = i % 2 ? i + 1 : i - 1; if (sib < heap.size() && heap[sib] > heap[p]) { good = false; say = text(heap[p], " is now above ", heap[sib], ", which is more serious. Compare both children first."); } }
    if (moves >= par + 8) lost = true;
}

// ---------------------------------------------------------------- 8
ParkingGame::ParkingGame(unsigned seed) {
    Dice dice(seed);
    for (int& s : bay) s = 0;
    AvlMap<int, int> used;
    auto newPlate = [&](int wantBay) { int t; do t = 11 + dice.roll(80); while (used.find(t) || (wantBay >= 0 && t % BAYS != wantBay)); used.put(t, 1); return t; };
    int crowd = dice.roll(BAYS);
    cars.push(newPlate(-1));
    cars.push(newPlate(crowd));
    cars.push(newPlate(-1));
    cars.push(newPlate(crowd));                          // a collision
    cars.push(newPlate((crowd + 1) % BAYS));          // pushed along by the collision
    cars.push(newPlate(-1));
    cars.push(newPlate(crowd));
    collect.push(cars[4]);
    collect.push(cars[0]);
    collect.push(cars[6]);
    par = cars.size() + collect.size();
    right(text("Car ", plate(), ". What is ", plate(), " % 11?"));
}
void ParkingGame::pick(int s) {
    if (won || lost || waiting || s < 0 || s >= BAYS) return;
    int t = plate(), want = (t % BAYS + probe) % BAYS;
    if (s != want) {
        if (probe == 0) wrong(text(t, " % 11 is ", t % BAYS, ", so start at bay ", t % BAYS, "."));
        else wrong(text("Not that one. Bay ", (want + BAYS - 1) % BAYS, " was taken, so try the very next one: bay ", want, "."));
        return;
    }
    bool here = storing() ? bay[s] == 0 : bay[s] == t;
    if (!here) { probe++; right(storing() ? text("Bay ", s, " is taken. Keep going to the right.") : text("Bay ", s, " has car ", bay[s], ". Keep going to the right.")); return; }
    if (storing()) bay[s] = t;
    moves++;
    dealt++;
    probe = 0;
    if (dealt == cars.size() + collect.size()) { won = true; right("Every car was found without walking past all the bays."); return; }
    right(storing() ? text("Parked. Next car: ", plate(), ".") : text(dealt == cars.size() ? "All parked. Now the owners come back. Find car " : "Found it. Now find car ", plate(), "."));
}

// ---------------------------------------------------------------- 9
const char* const SemesterGame::COURSE[N] = {"Programming", "Discrete Maths", "OOP", "Digital Logic", "Data Structures", "Computer Architecture", "Databases", "Algorithms", "Operating Systems", "Networks"};
SemesterGame::SemesterGame(unsigned) : needs(N, true) {
    int e[][2] = {{0, 2}, {2, 4}, {1, 4}, {3, 5}, {4, 6}, {4, 7}, {1, 7}, {4, 8}, {5, 8}, {8, 9}};
    for (auto& k : e) needs.addEdge(k[0], k[1]);
    for (int i = 0; i < N; i++) when.push(-1);
    // The fewest semesters: a breadth-first search over every possible set of finished courses.
    Vec<int> dist;
    for (int i = 0; i < (1 << N); i++) dist.push(-1);
    Queue<int> q;
    dist[0] = 0;
    q.enqueue(0);
    while (dist[(1 << N) - 1] < 0) {
        int set = q.dequeue();
        Vec<int> can;
        for (int c = 0; c < N; c++) {
            if (set >> c & 1) continue;
            bool ok = true;
            for (const Graph::Edge& k : needs.edges()) if (k.to == c && !(set >> k.from & 1)) ok = false;
            if (ok) can.push(c);
        }
        for (int i = 0; i < can.size(); i++)
            for (int j = i; j < can.size(); j++) { int to = set | 1 << can[i] | 1 << can[j]; if (dist[to] < 0) { dist[to] = dist[set] + 1; q.enqueue(to); } }
    }
    par = dist[(1 << N) - 1];
    right("Semester 1. Choose up to 2 courses.");
}
bool SemesterGame::ready(int c) const {
    for (const Graph::Edge& e : needs.edges()) if (e.to == c && (when[e.from] < 0 || when[e.from] == semester)) return false;
    return true;
}
void SemesterGame::pick(int c) {
    if (won || lost || waiting) return;
    if (when[c] >= 0 && when[c] != semester) { good = false; say = text(COURSE[c], " is already finished. Choose a course marked ready."); return; }
    int at = now.indexOf(c);
    if (at >= 0) { now.removeAt(at); when[c] = -1; right(text(COURSE[c], " is off the plan.")); return; }
    if (!ready(c)) {
        for (const Graph::Edge& e : needs.edges()) if (e.to == c && (when[e.from] < 0 || when[e.from] == semester)) { wrong(text(COURSE[c], " needs ", COURSE[e.from], " first.")); return; }
    }
    if (now.size() == PER) { good = false; say = "Two courses are enough for one semester."; return; }
    now.push(c);
    when[c] = semester;
    moves++;
    right(text(COURSE[c], " is on the plan."));
}
void SemesterGame::endSemester() {
    if (won || lost || waiting) return;
    if (now.empty()) { good = false; say = "Choose at least one course."; return; }
    now.clear();
    bool all = true;
    for (int w : when) if (w < 0) all = false;
    if (all) { won = true; right(text("Finished in ", semester, " semesters.")); return; }
    semester++;
    right(text("Semester ", semester, ". Which courses are ready now?"));
}

// ---------------------------------------------------------------- 10
PowerGame::PowerGame(unsigned seed) : map(9) {
    double xy[9][2] = {{10, 26}, {34, 10}, {62, 14}, {89, 24}, {22, 62}, {47, 46}, {72, 54}, {40, 88}, {84, 86}};
    for (auto& p : xy) place.push(Point2{p[0], p[1]});
    int e[][2] = {{0, 1}, {1, 2}, {2, 3}, {0, 4}, {1, 5}, {2, 5}, {2, 6}, {3, 6}, {4, 5}, {5, 6}, {4, 7}, {5, 7}, {6, 8}, {7, 8}, {3, 8}, {1, 4}};
    Dice dice(seed);
    Vec<int> prices;
    for (int i = 0; i < 16; i++) prices.push(i + 2 + (i > 8 ? 2 : 0));
    for (int i = 15; i > 0; i--) std::swap(prices[i], prices[dice.roll(i + 1)]);
    for (int i = 0; i < 16; i++) { map.addEdge(e[i][0], e[i][1], prices[i]); on.push(0); }
    for (int t : map.kruskal()) par += map.edges()[t].w;
    right("Choose a cable to lay it. Choose it again to take it away.");
}
bool PowerGame::closesLoop(int edge) const {
    Dsu sets(map.size());
    for (int i = 0; i < on.size(); i++) if (on[i] && i != edge) sets.join(map.edges()[i].from, map.edges()[i].to);
    return sets.same(map.edges()[edge].from, map.edges()[edge].to);
}
int PowerGame::lit() const {
    Dsu sets(map.size());
    for (int i = 0; i < on.size(); i++) if (on[i]) sets.join(map.edges()[i].from, map.edges()[i].to);
    int n = 0;
    for (int i = 0; i < map.size(); i++) if (sets.same(i, 0)) n++;
    return n;
}
void PowerGame::toggle(int e) {
    if (won || lost || waiting) return;
    on[e] = !on[e];
    moves++;
    cost += on[e] ? map.edges()[e].w : -map.edges()[e].w;
    if (!on[e]) right(text("Cable ", map.edges()[e].w, " is taken away."));
    else if (closesLoop(e)) { good = false; say = "That cable closes a loop. It costs money but lights no new building."; }
    else right(lit() == map.size() ? Str("Every building has power. Is this the cheapest way?") : text(lit(), " of ", map.size(), " buildings have power."));
}
void PowerGame::switchOn() {
    if (won || lost || waiting) return;
    if (lit() < map.size()) { good = false; say = text(map.size() - lit(), map.size() - lit() == 1 ? " building is still dark." : " buildings are still dark."); return; }
    won = true;
    right(cost == par ? text("Cost ", cost, ". Nobody can do it cheaper.") : text("Cost ", cost, ". Kruskal finds a way for ", par, "."));
}

// ---------------------------------------------------------------- 11
const char* const ShuttleGame::STOP[9] = {"Gate 2", "Admin Block", "ASAB", "C2 Cafe", "C1 Cafe", "NBS", "SEECS", "Medical Centre", "Gate 1"};
ShuttleGame::ShuttleGame(unsigned seed) : map(9) {
    double xy[9][2] = {{4, 44}, {23, 70}, {28, 20}, {42, 92}, {50, 6}, {54, 48}, {66, 88}, {82, 58}, {97, 10}};
    for (auto& p : xy) place.push(Point2{p[0], p[1]});
    // travel times in minutes, changed a little each game so that the answer cannot be learned by heart
    int e[][3] = {{0, 1, 4}, {0, 2, 6}, {1, 3, 3}, {1, 5, 6}, {2, 4, 3}, {2, 5, 4}, {3, 5, 5}, {3, 6, 2}, {4, 5, 4}, {4, 8, 12}, {5, 6, 2}, {5, 7, 5}, {6, 7, 4}, {7, 8, 5}};
    Dice dice(seed);
    for (auto& k : e) map.addEdge(k[0], k[1], k[2] + dice.roll(3));
    for (int i = 0; i < 9; i++) { dist.push(1 << 20); from.push(-1); done.push(0); }
    dist[0] = 0;
    par = 9;
    right("Start at Gate 2: its time is 0.");
}
void ShuttleGame::settle(int c) {
    if (won || lost || waiting) return;
    if (done[c]) { good = false; say = text(STOP[c], " is already finished. Choose a stop that is not finished yet."); return; }
    if (dist[c] >= 1 << 20) { wrong(text("No road to ", STOP[c], " is known yet.")); return; }
    int best = -1;
    for (int i = 0; i < 9; i++) if (!done[i] && (best < 0 || dist[i] < dist[best])) best = i;
    if (dist[best] < dist[c]) { wrong(text(STOP[best], " is nearer: ", dist[best], " minutes, not ", dist[c], ".")); return; }
    done[c] = 1;
    order.push(c);
    moves++;
    int better = 0;
    for (const Graph::Link& l : map.links(c))
        if (!done[l.to] && dist[c] + l.w < dist[l.to]) { dist[l.to] = dist[c] + l.w; from[l.to] = c; better++; }
    if (order.size() == 9) { won = true; right(text("Gate 2 to Gate 1 takes ", dist[8], " minutes, and no way is shorter.")); return; }
    right(better ? text(STOP[c], " is finished at ", dist[c], " minutes. ", better, better == 1 ? " neighbour has" : " neighbours have", " a better time now.") : text(STOP[c], " is finished at ", dist[c], " minutes. It helps nobody."));
}

// ---------------------------------------------------------------- 12
RadioGame::RadioGame(unsigned seed) {
    static const char* const WORDS[] = {"MEET ME NEAR THE LAKE", "NUST NEEDS MORE TREES", "CHAI AT C2 AFTER THE TEST"};
    message = WORDS[seed % 3];
    int count[128] = {0};
    for (int i = 0; i < message.size(); i++) count[(int)message[i]]++;
    for (int c = 0; c < 128; c++) if (count[c]) { piles.push(nodes.size()); nodes.push(Node{(char)c, count[c]}); }
    Huffman best;
    best.pack(message);
    par = best.bitsOut;
    right("Choose two piles to join. Their weights are added.");
}
void RadioGame::join(int a, int b) {
    if (won || lost || waiting || a == b) return;
    int x = piles[a], y = piles[b], w = nodes[x].weight + nodes[y].weight;
    int light1 = 1 << 20, light2 = 1 << 20;             // the two lightest piles
    for (int p : piles) { int k = nodes[p].weight; if (k < light1) { light2 = light1; light1 = k; } else if (k < light2) light2 = k; }
    good = w == light1 + light2;
    nodes.push(Node{0, w, x, y});
    piles[a < b ? a : b] = nodes.size() - 1;
    piles.removeAt(a < b ? b : a);
    moves++;
    bits += w;                                          // every letter below is now one bit deeper
    say = good ? text("Joined ", nodes[x].weight, " and ", nodes[y].weight, ". ", w, " letters became one bit longer.")
               : text("That made ", w, " letters one bit longer. Two lighter piles would have cost only ", light1 + light2, ".");
    if (piles.size() == 1) { won = true; say = bits <= par ? text(bits, " bits. No code can be shorter.") : text(bits, " bits. The best possible is ", par, "."); }
}

// ---------------------------------------------------------------- one move, played by the algorithm
// The level uses these for "Show one move" and "Watch the code", and the tests
// use them to prove that every level can be won with three stars.
void ExamGame::play() { look((lo + hi) / 2); }
void PlatesGame::play() { if (!pile.empty() && pile.top() == gone.size() + 1) leave(); else park(); }
void TrailGame::play() {
    if (foundLoop()) loop();
    else if (cur < 0) act(FINISH);
    else if (prev == cur) act(STEP_CUR);                // both hands are on the same node: move on
    else if (next[cur] == prev) act(STEP_PREV);         // this node is turned
    else if (aheadSet && ahead == next[cur]) act(TURN);
    else act(SAVE);
}
void LinesGame::play() { take(runs[0][a] < runs[1][b] ? 0 : 1); }
void BooksGame::play() { go(key() > tree[at].key); }
void ShelvesGame::play() {
    int low = -1;                                       // the lowest leaning node is repaired first
    for (int i = 0; i < tree.size(); i++) if (abs(balance(i)) > 1 && (low < 0 || height(i) < height(low))) low = i;
    if (low < 0) return;
    bool left = balance(low) > 0;                       // which side is too tall?
    int child = left ? tree[low].left : tree[low].right;
    bool bent = left ? balance(child) < 0 : balance(child) > 0;
    if (bent) rotate(child, !left);                     // a bent branch is made straight first
    else rotate(low, left);
}
void WardGame::play() {
    int best = -1;                                      // of those standing too low, the most urgent one
    for (int i = 1; i < heap.size(); i++) if (heap[i] > heap[(i - 1) / 2] && (best < 0 || heap[i] > heap[best])) best = i;
    swapUp(best);
}
void ParkingGame::play() { pick((plate() % BAYS + probe) % BAYS); }
void SemesterGame::play() {
    Vec<int> chain, topo = needs.topoOrder();           // how long is the chain of courses waiting behind each one?
    for (int i = 0; i < N; i++) chain.push(0);
    for (int i = N - 1; i >= 0; i--) for (const Graph::Link& l : needs.links(topo[i])) if (chain[l.to] + 1 > chain[topo[i]]) chain[topo[i]] = chain[l.to] + 1;
    int best = -1;
    for (int c = 0; c < N && now.size() < PER; c++) if (when[c] < 0 && ready(c) && (best < 0 || chain[c] > chain[best])) best = c;
    if (best >= 0) pick(best); else endSemester();
}
void PowerGame::play() {
    for (int i = 0; i < on.size(); i++) if (on[i] && closesLoop(i)) { toggle(i); return; }
    Vec<int> tree = map.kruskal();
    for (int i = 0; i < on.size(); i++) if (on[i] && tree.indexOf(i) < 0) { toggle(i); return; }
    for (int e : tree) if (!on[e]) { toggle(e); return; }
    switchOn();
}
void ShuttleGame::play() {
    int best = -1;
    for (int i = 0; i < 9; i++) if (!done[i] && (best < 0 || dist[i] < dist[best])) best = i;
    settle(best);
}
void RadioGame::play() {
    struct Pile { int weight, at; bool operator<(const Pile& o) const { return weight != o.weight ? weight < o.weight : at < o.at; } };
    MinHeap<Pile> light;
    for (int i = 0; i < piles.size(); i++) light.push(Pile{nodes[piles[i]].weight, i});
    int a = light.pop().at, b = light.pop().at;
    join(a, b);
}

Game* newGame(int level, unsigned seed) {
    switch (level) {
        case EXAM: return new ExamGame(seed);
        case PLATES: return new PlatesGame(seed);
        case TRAIL: return new TrailGame(seed);
        case LINES: return new LinesGame(seed);
        case BOOKS: return new BooksGame(seed);
        case SHELVES: return new ShelvesGame(seed);
        case WARD: return new WardGame(seed);
        case PARKING: return new ParkingGame(seed);
        case SEMESTER: return new SemesterGame(seed);
        case POWER: return new PowerGame(seed);
        case SHUTTLE: return new ShuttleGame(seed);
        default: return new RadioGame(seed);
    }
}
