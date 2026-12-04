// exercise.h - checks code that a student has written, and finds the smallest
// example that breaks it.
//
// An exercise is one normal C++ file with the right solution in it. The notes
// say which function the student has to write and how to test it:
//
//   //@ topic singly                the lesson it belongs to
//   //@ watch head                  what is compared afterwards; "a:n" is an array with n values
//   //@ make addTail(?) 0-6         called 0 to 6 times, to build the example
//   //@ try removeValue(?)          the call that is tested. ? is a number, # a place, + a place for inserting, $ a text
//   //@ tries 6                     several calls in a row, chosen from all "try" notes
//   //@ numbers sorted different    what the numbers have to be like
//   //@ write removeValue           the body of the next function is taken out
#pragma once
#include "../vm/vm.h"
#include "lesson.h"

struct Exercise {
    Str id, topic, hint, starter, solution;
    Lesson lesson;
    int level = 1;
    Str make;
    int least = 0, most = 0, tries = 1;
    bool sorted = false, different = false;
    Vec<Str> calls, watch, letters;
};
Exercise readExercise(const Str& id, const Str& source);

struct Verdict {
    bool right = false;
    int tests = 0;
    Problem problem;                    // it does not even compile
    Vec<Str> calls;                     // the smallest example that goes wrong, as calls; the last one fails
    Str before, should, is, why;        // the example, the right result, the student's result, what happened
    int step = -1;                      // when it went wrong, counted from the start of the last call
    int line = 0;
};
Verdict check(const Exercise& e, const Str& code);
