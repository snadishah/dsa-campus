//@ name N queens
//@ family recursion
//@ about Put one queen in every row so that none can attack another. Try a place, go on, and step back when it does not work. That is backtracking.
//@ used Timetables, sudoku solvers, puzzle games
//@ view board board
#include <iostream>
using namespace std;

const int N = 5;
int board[N][N];

bool safe(int row, int col) {
    for (int r = 0; r < row; r++) {
        for (int c = 0; c < N; c++) {
            if (board[r][c] == 1) {
                if (c == col || abs(c - col) == row - r) {
                    return false;
                }
            }
        }
    }
    return true;
}

bool place(int row) {
    if (row == N) {
        return true;
    }
    for (int col = 0; col < N; col++) {
        if (safe(row, col)) {
            board[row][col] = 1;
            if (place(row + 1)) {
                return true;
            }
            board[row][col] = 0;
        }
    }
    return false;
}

//@ quiet Clear the board.
void clear() {
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            board[r][c] = 0;
        }
    }
}

//@ op Solve | | O(n!) | Try, check, step back
bool solve() {
    clear();
    return place(0);
}

int main() {
    cout << solve();
    for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) if (board[r][c]) cout << c;
    return 0;
}
