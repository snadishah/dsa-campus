// practice.cpp - see practice.h
#include "practice.h"

const char* const Practice::TOPIC[TOPICS] = {"Pointers", "Linked lists", "Stacks and queues", "Growth (Big O)", "Searching and sorting", "Trees", "Heaps", "Hashing", "Graphs", "What does it print?"};

Practice::Practice(unsigned seed) : dice(seed | 1) {
    for (int i = 0; i < BANK_COUNT + TRACE_KINDS; i++) cards.push(Card());
    // a first order: shuffled, so that nobody learns the order by heart
    Vec<int> mix;
    for (int i = 0; i < cards.size(); i++) mix.push(i);
    for (int i = mix.size() - 1; i > 0; i--) { dice = dice * 1103515245u + 12345u; std::swap(mix[i], mix[(dice >> 8) % (i + 1)]); }
    for (int i = 0; i < mix.size(); i++) { cards[mix[i]].due = i - mix.size(); order.push(Turn{cards[mix[i]].due, mix[i]}); }
}

void Practice::next(int topic) {
    // take questions from the heap until one has the right topic, then put the others back
    Vec<Turn> aside;
    int id = -1;
    while (!order.empty()) {
        Turn t = order.pop();
        if ((topic < 0 || topicOf(t.id) == topic) && t.id != now.id) { id = t.id; break; }
        aside.push(t);
    }
    for (const Turn& t : aside) order.push(t);
    if (id < 0) return;
    dice = dice * 1103515245u + 12345u;
    Asked a;
    a.id = id;
    a.topic = TOPIC[topicOf(id)];
    a.right = (dice >> 10) % 4;
    if (id < BANK_COUNT) {
        const Question& q = BANK[id];
        a.prompt = q.prompt; a.explain = q.explain; a.lesson = q.lesson; a.source = q.source;
        for (int i = 0; i < 4; i++) a.options[(i + a.right) % 4] = q.options[i];
    } else {
        Trace t = makeTrace(id - BANK_COUNT, dice);
        a.prompt = "What does this program print?";
        a.code = t.code; a.explain = t.explain; a.lesson = t.lesson;
        a.options[a.right] = t.answer;
        for (int i = 0; i < 3; i++) a.options[(a.right + 1 + i) % 4] = t.wrong[i];
    }
    now = a;
}

bool Practice::answer(int option) {
    if (now.id < 0) return false;
    Card& c = cards[now.id];
    bool ok = option == now.right;
    c.box = ok ? (c.box < 4 ? c.box + 1 : 4) : 0;
    clock++;
    static const int WAIT[5] = {4, 12, 30, 80, 200};
    c.due = clock + WAIT[c.box];
    order.push(Turn{c.due, now.id});
    return ok;
}

Str Practice::save() const {
    Str s = text(clock);
    for (const Card& c : cards) { s += ' '; s += text(c.box, ":", c.due); }
    return s;
}
void Practice::load(const Str& s) {
    const char* p = s.c();
    char* end;
    int saved = strtol(p, &end, 10), i = 0;
    Vec<Card> fresh;
    for (p = end; *p == ' ' && i < cards.size(); i++) {
        Card c;
        c.box = strtol(p + 1, &end, 10);
        if (*end != ':' || c.box < 0 || c.box > 4) return;
        c.due = strtol(end + 1, &end, 10);
        fresh.push(c);
        p = end;
    }
    if (fresh.size() != cards.size()) return;           // saved by another version
    clock = saved;
    cards = fresh;
    order.clear();
    for (int k = 0; k < cards.size(); k++) order.push(Turn{cards[k].due, k});
}
