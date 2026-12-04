// campus.h - the real NUST H-12 campus: buildings, roads and places.
//
// The roads are a graph with more than three thousand crossings (OpenStreetMap).
// Finding a way on it uses the structures from ds/: a min-heap, a queue, hash
// maps and disjoint sets. The search box uses the trie.
#pragma once
#include "../ds/graph.h"
#include "../ds/hashmap.h"
#include "../ds/trie.h"
#include "../json.h"

struct Place {
    Str id, name, learn, about;
    double x, z;
    Vec<Str> lessons;
    Vec<int> levels;
};
struct Outline { Str kind, name; double size = 0; Vec<double> xz; };     // building, road or area

enum Way { DIJKSTRA, ASTAR, BREADTH };
struct Route {
    Vec<int> path;                      // crossings from start to end
    Vec<int> seen;                      // crossings in the order in which they were finished
    Vec<int> seenFrom;                  // ... and where each was reached from
    double metres = 0;
};

class Campus {
public:
    Vec<Place> places;
    Vec<double> border;
    Vec<Outline> buildings, roads, areas;
    Vec<double> cx, cz;                 // crossings
    Graph streets;                      // weights in centimetres

    Campus(const Str& map, const Str& placeList);
    int nearest(double x, double z) const;                      // crossing
    Route route(int from, int to, Way how) const;
    Vec<int> search(const Str& typed) const;                    // numbers of targets
    struct Target { Str name, sub, place; double x, z; };       // what the search box and the route menu can find
    Vec<Target> targets;
private:
    Trie index;
    Vec<char> reachable;                // crossings that belong to the big connected part
};
