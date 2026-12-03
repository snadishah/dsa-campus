// A tiny test helper: CHECK(something) prints the line if it is false.
#pragma once
#include <cstdio>
extern int checks, failures;
#define CHECK(x) do { checks++; if (!(x)) { failures++; printf("  FAILED %s:%d  %s\n", __FILE__, __LINE__, #x); } } while (0)
