// lesson.h - reads the //@ notes inside a lesson file.
//
//   //@ name AVL tree
//   //@ op Insert | key=25 | O(log n) | what it does      <- describes the next function
//   //@ view heap a n                                     <- how to draw it
#pragma once
#include "../ds/vec.h"
#include "../ds/str.h"

struct LessonFile { const char* id; const char* source; };
extern const LessonFile LESSON_FILES[];
extern const int LESSON_COUNT;
extern const LessonFile SOURCE_FILES[];        // our own structures, to show them in "How it is built"
extern const int SOURCE_COUNT;
extern const LessonFile EXERCISE_FILES[];
extern const int EXERCISE_COUNT;
extern const LessonFile DATA_FILES[];          // the campus map, the list of places and the guided tours
extern const int DATA_COUNT;

struct OpParam { Str name, value; bool quoted = false, letter = false; };
struct Op { Str label, func, cost, hint; Vec<OpParam> params; int line = 0; };

struct Lesson {
    Str id, name, family, about, used, source;
    Vec<Str> labels;                    // names for the nodes of a graph
    Str view, viewArgs, open, show;     // how to draw it
    Str editArray, editCount;           // an array the user may type into
    Str setup;                          // function that builds the starting structure
    Vec<Op> ops;
    Vec<Str> quiet, quietNote;          // functions shown as a single step
};

// Reads the notes. Functions after "op" and "setup" notes are found by name.
Lesson readLesson(const Str& id, const Str& source);
Vec<Str> split(const Str& s, char by);
Str trim(const Str& s);
