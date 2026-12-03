// picture.cpp - sends a picture to the screen
#include "picture.h"

void Picture::write(Json& j) const {
    j.open();
    j.name("items").list();
    for (const Item& i : items) {
        j.open().put("id", i.id).put("kind", i.kind).put("x", i.x).put("y", i.y).put("z", i.z);
        if (i.size != 1) j.put("size", i.size);
        if (!i.text.empty()) j.put("text", i.text);
        if (!i.sub.empty()) j.put("sub", i.sub);
        if (*i.look) j.put("look", i.look);
        if (i.act >= 0) j.put("act", i.act);
        j.close();
    }
    j.end().name("links").list();
    for (const Link& l : links) {
        j.open().put("id", l.id).put("ax", l.ax).put("az", l.az).put("bx", l.bx).put("bz", l.bz);
        if (*l.look) j.put("look", l.look);
        if (l.arrow) j.flag("arrow", true);
        if (!l.text.empty()) j.put("text", l.text);
        if (l.bend != 0) j.put("bend", l.bend);
        if (l.act >= 0) j.put("act", l.act);
        j.close();
    }
    j.end().name("signs").list();
    for (const Sign& s : signs) j.open().put("id", s.id).put("text", s.text).put("x", s.x).put("z", s.z).put("slot", s.slot).close();
    j.end().close();
}
