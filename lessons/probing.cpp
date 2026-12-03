//@ name Hash table, probing
//@ family hashing
//@ about Everything lives in one array. If a place is taken, try the next one. A deleted place is marked, not emptied, or later searches would stop too early.
//@ used Fast lookup tables in game engines and databases
//@ view boxes table SIZE
#include <iostream>
using namespace std;

const int SIZE = 11;
const int EMPTY = 0;
const int DELETED = -1;
int table[SIZE];

//@ op Park a car | key=37 | O(1) average | Walk to the first free place
int insert(int key) {
    int i = key % SIZE;
    int tries = 0;
    while (table[i] > 0 && tries < SIZE) {
        i = (i + 1) % SIZE;
        tries++;
    }
    if (tries == SIZE) {
        cout << "Table is full" << endl;
        return -1;
    }
    table[i] = key;
    return i;
}

//@ op Find a car | key=26 | O(1) average | Stop at the key or at an empty place
int search(int key) {
    int i = key % SIZE;
    int tries = 0;
    while (table[i] != EMPTY && tries < SIZE) {
        if (table[i] == key) {
            return i;
        }
        i = (i + 1) % SIZE;
        tries++;
    }
    return -1;
}

//@ op Car leaves | key=15 | O(1) average | Leave a marker behind
void remove(int key) {
    int i = search(key);
    if (i != -1) {
        table[i] = DELETED;
    }
}

//@ setup
void setup() {
    insert(15);
    insert(26);
    insert(4);
    insert(9);
    insert(33);
    insert(21);
}

int main() {
    setup();
    cout << search(26) << " " << insert(37) << " ";
    remove(15);
    cout << search(26);
    return 0;
}
