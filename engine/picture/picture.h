// picture.h - what the screen has to draw, worked out here in C++.
//
// The screen (JavaScript and three.js) knows nothing about queues or trees. It
// receives a list of things with an id and a place on the floor. When a thing
// with the same id has a new place in the next picture, it walks there.
//
//   x goes right, z comes towards you, y goes up. A person is about 1 high.
#pragma once
#include "../game/rules.h"
#include "../json.h"
#include "../learn/lesson.h"
#include "../vm/vm.h"

struct Item {
    Str id;
    const char* kind;                   // person, plate, car, book ...
    double x, y, z;
    double size = 1;                    // graduates: height, plates and disks: width
    Str text, sub;                      // the big label and a small one under it
    const char* look = "";              // now: being read, set: just changed, done, off: not in play, bad, aside
    int act = -1;                       // games: what a click on it means
};
struct Link {
    Str id;
    double ax, az, bx, bz;              // from a to b, on the floor
    const char* look = "";
    bool arrow = true;
    Str text;
    double bend = 0;                    // sideways curve, for links that go back
    int act = -1;
};
struct Sign { Str id, text; double x, z; int slot; };       // the name of a variable, standing at a place

struct Picture {
    Vec<Item> items;
    Vec<Link> links;
    Vec<Sign> signs;
    Item& add(const Str& id, const char* kind, double x, double z, const Str& text = Str()) {
        Item i; i.id = id; i.kind = kind; i.x = x; i.y = 0; i.z = z; i.text = text;
        return items.push(i);
    }
    Link& join(const Str& id, double ax, double az, double bx, double bz) {
        Link l; l.id = id; l.ax = ax; l.az = az; l.bx = bx; l.bz = bz;
        return links.push(l);
    }
    void sign(const Str& name, double x, double z) {
        int slot = 0, same = 0;
        for (const Sign& s : signs) {
            if (std::fabs(s.x - x) < 0.1 && std::fabs(s.z - z) < 0.1) { if (s.text == name) return; slot++; }
            if (s.text == name) same++;
        }
        signs.push(Sign{same ? text(name, "#", same) : name, name, x, z, slot});
    }
    void write(Json& j) const;
};

Picture lessonPicture(const Vm& vm, const Lesson& lesson, bool flat = false);   // the step that the machine is showing; flat: as a textbook diagram
Picture gamePicture(int level, const Game& game, int chosen);   // chosen: a node that was picked first, or -1
