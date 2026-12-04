// rules.h - the rules of every level, without any drawing. The same file is
// compiled into the tests, where small robots play each level to prove that it
// can be won and that three stars are possible.
//
// Every "par" comes from running the real algorithm in engine/ds on the same data.
#pragma once
#include "../ds/avl.h"
#include "../ds/graph.h"
#include "../ds/huffman.h"
#include "../ds/stack.h"
#include "../ds/str.h"

enum LevelId { EXAM, PLATES, TRAIL, LINES, BOOKS, SHELVES, WARD, PARKING, SEMESTER, POWER, SHUTTLE, RADIO, LEVELS };

struct LevelInfo {
    const char *name, *structure, *lesson, *goal;       // goal: one sentence, what to do
    const char* lesson_learned;                         // shown after winning
    const char* counts;                                 // what is counted, or null when only mistakes matter
    const char* place;                                  // where on the campus it is played
    int needs[2];                                       // levels that must be won first, -1 = none
};
extern const LevelInfo LEVEL_INFO[LEVELS];
const Graph& levelGraph();                              // which level opens which
const Vec<int>& levelOrder();                           // a topological order of them

struct Point2 { double x, y; };                         // 0..100 on the map
const int LIVES = 3;                                  // mistakes allowed

class Dice {                                            // a small random number generator
    unsigned s;
public:
    explicit Dice(unsigned seed = 1) : s(seed ? seed : 1) {}
    int roll(int n) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (int)(s % (unsigned)n); }
};

struct Game {
    bool won = false, lost = false;
    int moves = 0, par = 0, mistakes = 0;
    Str say;                                            // what just happened, in plain words
    bool good = true;                                   // was it a good move?
    int helped = 0;                                     // how many moves the code made for the player
    virtual ~Game() {}
    bool waiting = false;                               // a short pause, so that the player can see what happened
    virtual void play() = 0;                            // one move, chosen the way the real algorithm chooses it
    virtual void proceed() { waiting = false; }         // the pause is over: what happens next?
    void step() { if (waiting) proceed(); else play(); }
    virtual int yours() const { return moves; }         // the number that is compared with par
    int stars() const { int s = score(); return helped > 2 && s > 1 ? 1 : helped && s > 2 ? 2 : s; }

protected:
    virtual int score() const { return !won ? 0 : mistakes == 0 ? 3 : mistakes == 1 ? 2 : 1; }
    void wrong(const Str& why) { good = false; say = why; if (++mistakes >= LIVES) lost = true; }
    void right(const Str& what) { good = true; say = what; }
    int byExtra(int a, int b) const { int extra = moves - par; return !won ? 0 : extra <= 0 ? 3 : extra <= a ? 2 : extra <= b ? 1 : 1; }
};

// 1. Binary search: find one exam paper among many sorted ones.
struct ExamGame : Game {
    int round = 0, target = 0, lo = 0, hi = 0, looks = 0, best = 0;
    Vec<int> length;
    Vec<char> open;
    Dice dice;
    explicit ExamGame(unsigned seed);
    void deal();
    void proceed() override;
    void play() override;
    void look(int i);
    int score() const override { return byExtra(2, 6); }
};

// 2. Stack: plates must go out in order, with only one pile to keep them on.
struct PlatesGame : Game {
    Vec<int> coming, gone;                              // coming: the next plate is at the end
    Stack<int> pile;
    explicit PlatesGame(unsigned seed);
    void park();
    void play() override;
    void leave();
};

// 3. Linked list: turn every arrow around without losing a node.
struct TrailGame : Game {
    enum Do { SAVE, TURN, STEP_PREV, STEP_CUR, FINISH };        // next = cur->next, cur->next = prev, prev = cur, cur = next, head = prev
    static const int N = 6;
    int next[N], head = 0, prev = -1, cur = 0, ahead = -1;      // -1 is null, ahead is the variable called next
    bool aheadSet = false;
    Vec<int> history;
    int lostNode = -1;                                          // shown falling off for a moment
    explicit TrailGame(unsigned seed);
    void play() override;
    void act(Do what);
    bool foundLoop() const;                                     // the same four lines in the right order, twice
    void loop();                                                // ... so let the computer repeat them
private:
    Vec<char> held() const;
};

// 4. Merge: two sorted lines become one.
struct LinesGame : Game {
    Vec<Vec<int>> runs;                                 // sorted runs waiting to be merged, first two are active
    Vec<int> out;
    int a = 0, b = 0;                                   // how many were taken from each
    explicit LinesGame(unsigned seed);
    void proceed() override;
    void play() override;
    void take(int side);                                // 0 or 1
private:
    void close();
};

// 5. Binary search tree: steer each key to its place.
struct BooksGame : Game {
    struct Node { int key, left = -1, right = -1; };
    Vec<Node> tree;
    Vec<int> keys;
    int at = 0, dealt = 0;                              // at: the node the key is standing on
    explicit BooksGame(unsigned seed);
    void play() override;
    void go(bool right);
    int key() const { return keys[dealt]; }
};

// 6. AVL: rotate until the tree is level again.
struct ShelvesGame : Game {
    struct Node { int key; int left = -1, right = -1; };
    Vec<Node> tree;
    Vec<int> keys;
    int root = -1, dealt = 0;
    explicit ShelvesGame(unsigned seed);
    int height(int n) const { if (n < 0) return 0; int l = height(tree[n].left), r = height(tree[n].right); return (l > r ? l : r) + 1; }
    int balance(int n) const { return height(tree[n].left) - height(tree[n].right); }
    bool level() const;
    void proceed() override { waiting = false; nextKey(); }
    void play() override;
    void rotate(int node, bool toRight);
    void nextKey();                                     // drops one key in
    int score() const override { return byExtra(1, 3); }
};

// 7. Heap: the most urgent patient must always be on top.
struct WardGame : Game {
    Vec<int> heap;                                      // urgency, biggest first
    Vec<int> plan;                                      // what happens: >0 arrival, 0 the doctor takes the top one
    int done = 0;
    bool sinking = false;
    int taken = 0;                                      // the patient who was just seen
    explicit WardGame(unsigned seed);
    void proceed() override { waiting = false; nextEvent(); }
    void play() override;
    void swapUp(int i);                                 // swap place i with its parent
    bool valid() const;
    void nextEvent();                                   // one arrival, or one visit of the doctor
    int score() const override { return byExtra(1, 4); }
};

// 8. Hash table with probing: bay = number plate % 11, next free bay if taken.
struct ParkingGame : Game {
    static const int BAYS = 11;
    int bay[BAYS];                                 // 0 = free
    Vec<int> cars, collect;
    int dealt = 0, probe = 0;                           // probe: how many bays were already tried
    explicit ParkingGame(unsigned seed);
    bool storing() const { return dealt < cars.size(); }
    int plate() const { return storing() ? cars[dealt] : collect[dealt - cars.size()]; }
    void play() override;
    void pick(int s);
};

// 9. Topological order: finish the degree in as few semesters as possible.
struct SemesterGame : Game {
    static const int N = 10, PER = 2;
    static const char* const COURSE[N];
    Graph needs;                                        // from -> to: from must come first
    Vec<int> when;                                      // semester of each course, -1 = not taken
    Vec<int> now;                                       // chosen for this semester
    int semester = 1;
    explicit SemesterGame(unsigned seed);
    bool ready(int c) const;
    int yours() const override { return semester; }
    void pick(int c);
    void play() override;
    void endSemester();
    int score() const override { return !won ? 0 : semester <= par ? (mistakes ? 2 : 3) : semester == par + 1 ? 2 : 1; }
};

// 10. Minimum spanning tree: give every building power with the least cable.
struct PowerGame : Game {
    Graph map;
    Vec<Point2> place;
    Vec<char> on;
    int cost = 0;
    explicit PowerGame(unsigned seed);
    int yours() const override { return cost; }
    void toggle(int edge);
    void play() override;
    void switchOn();
    bool closesLoop(int edge) const;                    // would this cable join buildings that are already joined?
    int lit() const;                                    // buildings joined to the first one
    int score() const override { return !won ? 0 : cost == par ? 3 : cost <= par * 1.15 ? 2 : 1; }
};

// 11. Dijkstra: always finish the nearest stop that is left.
struct ShuttleGame : Game {
    static const char* const STOP[9];
    Graph map;
    Vec<Point2> place;
    Vec<int> dist, from;
    Vec<char> done;
    Vec<int> order;
    int target = 8;
    explicit ShuttleGame(unsigned seed);
    void play() override;
    void settle(int stop);
};

// 12. Huffman: join the lightest piles until one tree is left.
struct RadioGame : Game {
    struct Node { char letter; int weight, left = -1, right = -1; };
    Str message;
    Vec<Node> nodes;
    Vec<int> piles;                                     // roots that are still separate
    int bits = 0;                                       // cost so far
    explicit RadioGame(unsigned seed);
    void play() override;
    int yours() const override { return bits; }
    void join(int a, int b);                            // positions in piles
    int score() const override { return !won ? 0 : bits <= par ? 3 : bits <= par + 3 ? 2 : 1; }
};

Game* newGame(int level, unsigned seed);
