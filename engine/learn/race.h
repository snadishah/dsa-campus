// race.h - the sorting race and the time measurements. Both run the structures
// from ds/ for real: the race records what each sort does, the measurements
// use the clock of your computer.
#pragma once
#include "../json.h"

const int SORTS = 6;
extern const char* const SORT_NAME[SORTS];
void raceJson(Json& j, int n, int order, unsigned seed);        // order: 0 mixed, 1 nearly sorted, 2 backwards, 3 few different

const int TESTS = 3;
struct TimeTest { const char *name, *about; const char* line[6]; const char* grows[6]; int lines; int most[6]; };
extern const TimeTest TIME_TEST[TESTS];
double measure(int test, int line, int n, double (*clock)());   // milliseconds for one run
