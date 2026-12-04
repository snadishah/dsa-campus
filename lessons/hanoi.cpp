//@ name Towers of Hanoi
//@ family recursion
//@ about Move the whole tower, one disk at a time, never a big disk on a small one. The trick: move everything above the big disk away first. That is the same puzzle, one disk smaller.
//@ used Teaching recursion since 1883
//@ view towers peg
#include <iostream>
using namespace std;

int peg[3][6];
int height[3];

void moveDisk(int from, int to) {
    height[from]--;
    int disk = peg[from][height[from]];
    peg[from][height[from]] = 0;
    peg[to][height[to]] = disk;
    height[to]++;
}

void hanoi(int disks, int from, int to, int spare) {
    if (disks == 0) {
        return;
    }
    hanoi(disks - 1, from, spare, to);
    moveDisk(from, to);
    hanoi(disks - 1, spare, to, from);
}

//@ quiet Build the tower on the first peg.
void build(int disks) {
    for (int p = 0; p < 3; p++) {
        height[p] = 0;
        for (int i = 0; i < 6; i++) peg[p][i] = 0;
    }
    for (int d = disks; d >= 1; d--) {
        peg[0][height[0]++] = d;
    }
}

//@ op Move the tower | disks=3 | O(2^n) | 3 disks need 7 moves, 64 disks need longer than the universe has existed
void solve(int disks) {
    if (disks > 6) {
        disks = 6;
    }
    build(disks);
    hanoi(disks, 0, 2, 1);
}

//@ setup
void setup() {
    build(4);
}

int main() {
    solve(3);
    for (int i = 0; i < height[2]; i++) cout << peg[2][i];
    return 0;
}
