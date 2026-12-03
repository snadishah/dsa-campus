// practice.h - viva practice that remembers what you get wrong.
//
// Every question has a box, 0 to 4. A right answer moves it up one box, a wrong
// one sends it back to box 0. The higher the box, the longer until it returns.
// The next question is the top of a min-heap ordered by that moment.
#pragma once
#include "../ds/heap.h"
#include "bank.h"

struct Asked {                          // a question that is ready to be shown
    int id = -1;
    Str topic, prompt, code, options[4], explain, lesson, source;
    int right = 0;
};

class Practice {
    struct Card { int due = 0, box = 0; };
    struct Turn { int due, id; bool operator<(const Turn& o) const { return due != o.due ? due < o.due : id < o.id; } };
    Vec<Card> cards;
    MinHeap<Turn> order;
    int clock = 0;
    unsigned dice;
public:
    static const char* const TOPIC[TOPICS];
    Asked now;
    explicit Practice(unsigned seed);
    int topicOf(int id) const { return id < BANK_COUNT ? BANK[id].topic : TRACES; }
    int total() const { return cards.size(); }
    int box(int id) const { return cards[id].box; }
    void next(int topic);               // -1 = any topic
    bool answer(int option);            // true when it was right
    int waiting(int* ids, int most) const { int n = 0; for (; n < order.size() && n < most; n++) ids[n] = order.at(n).id; return n; }
    Str save() const;
    void load(const Str& s);
};
