//@ name Knapsack and coins
//@ family recursion
//@ about Two classic table problems. Every square of the table answers a smaller question, using squares above it or to its left that are already filled in.
//@ used Packing a lorry, choosing projects for a budget, giving change with the fewest coins
//@ view grid table
#include <iostream>
using namespace std;

const int ROWS = 5;
const int COLS = 8;
int table[ROWS][COLS];
int weight[4] = {1, 3, 4, 5};
int worth[4] = {15, 50, 60, 90};
int coin[3] = {1, 3, 4};

//@ quiet Empty the table first.
void clear() {
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            table[i][j] = 0;
        }
    }
}

//@ op Knapsack | room=7 | O(n · W) | For every item and every bag size: take the item, or leave it
int knapsack(int room) {
    clear();
    if (room < 0 || room >= COLS) {
        cout << "Choose a bag size from 0 to " << COLS - 1 << endl;
        return 0;
    }
    for (int i = 1; i <= 4; i++) {
        for (int c = 0; c <= room; c++) {
            table[i][c] = table[i - 1][c];
            if (weight[i - 1] <= c) {
                int take = table[i - 1][c - weight[i - 1]] + worth[i - 1];
                if (take > table[i][c]) {
                    table[i][c] = take;
                }
            }
        }
    }
    cout << "The best bag is worth " << table[4][room] << endl;
    return table[4][room];
}

//@ op Fewest coins | amount=6 | O(n · amount) | Without this coin, or one more of it: keep the smaller count
int fewestCoins(int amount) {
    clear();
    if (amount < 0 || amount >= COLS) {
        cout << "Choose an amount from 0 to " << COLS - 1 << endl;
        return 0;
    }
    for (int x = 1; x <= amount; x++) {
        table[0][x] = 99;
    }
    for (int i = 1; i <= 3; i++) {
        for (int x = 0; x <= amount; x++) {
            table[i][x] = table[i - 1][x];
            if (coin[i - 1] <= x && table[i][x - coin[i - 1]] + 1 < table[i][x]) {
                table[i][x] = table[i][x - coin[i - 1]] + 1;
            }
        }
    }
    cout << amount << " needs " << table[3][amount] << " coins" << endl;
    return table[3][amount];
}

//@ op Ways to pay | amount=7 | O(n · amount) | Ways without this coin, plus ways that use it once more
int waysToPay(int amount) {
    clear();
    if (amount < 0 || amount >= COLS) {
        cout << "Choose an amount from 0 to " << COLS - 1 << endl;
        return 0;
    }
    table[0][0] = 1;
    for (int i = 1; i <= 3; i++) {
        for (int x = 0; x <= amount; x++) {
            table[i][x] = table[i - 1][x];
            if (coin[i - 1] <= x) {
                table[i][x] = table[i][x] + table[i][x - coin[i - 1]];
            }
        }
    }
    cout << table[3][amount] << " ways to pay " << amount << endl;
    return table[3][amount];
}

int main() {
    knapsack(7);
    fewestCoins(6);
    waysToPay(7);
    return 0;
}
