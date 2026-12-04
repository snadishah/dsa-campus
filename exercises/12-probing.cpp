//@ name Search with linear probing
//@ topic probing
//@ level 3
//@ about Write `search`. The table uses linear probing: 0 is an empty box and -1 is a deleted one. Return the index of `key`, or -1 if it is not in the table.
//@ hint Stop at an **empty** box, but not at a deleted one. And do not run in circles when the table is full.
//@ view boxes table SIZE
//@ make insert(?) 0-6
//@ numbers different
//@ tries 4
//@ try remove(?)
//@ try search(?)
//@ try search(?)
#include <iostream>
using namespace std;

const int SIZE = 7;
int table[SIZE];

//@ op insert | key=10
void insert(int key) {
    int i = key % SIZE;
    int tries = 0;
    while (table[i] > 0 && tries < SIZE) {
        i = (i + 1) % SIZE;
        tries++;
    }
    if (tries < SIZE) {
        table[i] = key;
    }
}

//@ op remove | key=10
void remove(int key) {
    for (int i = 0; i < SIZE; i++) {
        if (table[i] == key) {
            table[i] = -1;
            return;
        }
    }
}

//@ write search
//@ op search | key=10
int search(int key) {
    int i = key % SIZE;
    int tries = 0;
    while (table[i] != 0 && tries < SIZE) {
        if (table[i] == key) {
            return i;
        }
        i = (i + 1) % SIZE;
        tries++;
    }
    return -1;
}

int main() {
    return 0;
}
