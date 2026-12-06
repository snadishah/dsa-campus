// race.h - the sorting race and the time measurements. Both run the structures
// from ds/ for real: the race records what each sort does, the measurements
// use the clock of your computer.
#pragma once
#include "../json.h"
#include "../ds/vec.h"

const int SORTS = 12;
extern const char* const SORT_NAME[SORTS];
void raceJson(Json& j, int n, int order, unsigned seed, int lanes);   // order: 0 mixed, 1 nearly sorted, 2 backwards, 3 few different; lanes: one bit per sort

const int FINDS = 6;
extern const char* const FIND_NAME[FINDS];
void searchJson(Json& j, int n, int spread, bool missing, unsigned seed);   // spread: 0 even, 1 bunched up
int findIn(int which, const Vec<int>& a, int key);                         // the place of key in sorted a, or -1

const int TESTS = 6;
struct TimeTest { const char *name, *about; const char* line[6]; const char* grows[6]; int lines; int most[6]; };
extern const TimeTest TIME_TEST[TESTS];
double measure(int test, int line, int n, double (*clock)());   // milliseconds for one run
