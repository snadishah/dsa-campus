// bank.h - viva questions: written ones, and ones that are made up on the spot
// and answered by running real C++.
#pragma once
#include "../vm/vm.h"

enum Topic { POINTERS, LISTS, STACKS, GROWTH, SORTING, TREES, HEAPS, HASHING, GRAPHS, TRACES, TOPICS };
struct Question {
    Topic topic;
    const char* source;         // the CS-250 lecture it comes from, or empty
    const char* prompt;
    const char* options[4];     // the first one is right
    const char* explain;
    const char* lesson;         // where to see it
};
extern const Question BANK[];
extern const int BANK_COUNT;

struct Trace { Str code, answer, explain, lesson; Vec<Str> wrong; };
const int TRACE_KINDS = 8;
Trace makeTrace(int kind, unsigned seed);       // a short program with fresh numbers; our own C++ machine finds the answer
