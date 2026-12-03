// memory.cpp - the simulated memory and its reversible log.
#include "vm.h"

void Memory::reset() {
    for (Cell& c : cells) c = Cell();
    blocks.clear();
    byAddress.clear();
    log.clear();
    now = 0;
}

void Memory::write(int at, const Cell& c) {
    Cell& old = cells[at];
    if (old.kind == c.kind && old.i == c.i && old.d == c.d) return;     // nothing changed, nothing to log
    log.push(Change{'w', at, old, c});
    old = c;
    now++;
}

// First fit: walk the live blocks in address order and use the first gap that
// is big enough. Freed memory is reused, exactly like a real heap, so a
// dangling pointer may later point at somebody else's data.
int Memory::allocate(Type* elem, int count, bool array, int line) {
    int need = elem->cells() * count;
    if (need < 1) need = 1;
    int place = HEAP;
    Vec<AvlMap<int, int>::Node*> live = byAddress.inOrder();
    for (auto* n : live) {
        if (n->key - place >= need) break;
        place = n->key + blocks[n->value].cells + 1;                    // one word apart
    }
    if (place + need >= TOP) return -1;
    blocks.push(Block{place, need, elem, count, array, true, line});
    int id = blocks.size() - 1;
    byAddress.put(place, id);
    log.push(Change{'n', id, Cell(), Cell()});
    now++;
    for (int i = 0; i < need; i++) write(place + i, Cell());            // fresh memory holds garbage
    return id;
}

void Memory::release(int id) {
    blocks[id].live = false;
    byAddress.erase(blocks[id].addr);
    log.push(Change{'d', id, Cell(), Cell()});
    now++;
}

// The block with the largest start address <= addr is the only candidate.
int Memory::blockAt(int addr) const {
    auto* n = byAddress.floor(addr);
    if (!n || addr >= n->key + blocks[n->value].cells) return -1;
    return n->value;
}

void Memory::seek(int t) {
    while (now > t) {                                                   // undo the newest change
        const Change& c = log[--now];
        if (c.kind == 'w') cells[c.at] = c.before;
        else {
            bool live = c.kind == 'd';                                  // undoing a delete brings it back
            blocks[c.at].live = live;
            if (live) byAddress.put(blocks[c.at].addr, c.at); else byAddress.erase(blocks[c.at].addr);
        }
    }
    while (now < t) {                                                   // redo the next change
        const Change& c = log[now++];
        if (c.kind == 'w') cells[c.at] = c.after;
        else {
            bool live = c.kind == 'n';
            blocks[c.at].live = live;
            if (live) byAddress.put(blocks[c.at].addr, c.at); else byAddress.erase(blocks[c.at].addr);
        }
    }
}
