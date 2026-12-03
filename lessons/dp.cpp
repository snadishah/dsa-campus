//@ name Dynamic programming
//@ family recursion
//@ about Solve every small version of the question once and keep the answers in a table. Each new answer is built from neighbours that are already filled in.
//@ used Spell checkers, comparing DNA, the "did you mean" in this app's search
//@ view grid table
#include <iostream>
using namespace std;

const int N = 8;
int table[N][N];

//@ quiet Empty the table first.
void clear() {
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) table[i][j] = 0;
    }
}

//@ op Edit distance | a="stack" b="track" | O(n m) | Fewest changes to turn one word into the other
int editDistance(string a, string b) {
    clear();
    for (int i = 0; i <= a.length(); i++) table[i][0] = i;
    for (int j = 0; j <= b.length(); j++) table[0][j] = j;
    for (int i = 1; i <= a.length(); i++) {
        for (int j = 1; j <= b.length(); j++) {
            if (a[i - 1] == b[j - 1]) {
                table[i][j] = table[i - 1][j - 1];
            } else {
                int change = table[i - 1][j - 1];
                int remove = table[i - 1][j];
                int insert = table[i][j - 1];
                table[i][j] = min(change, min(remove, insert)) + 1;
            }
        }
    }
    return table[a.length()][b.length()];
}

//@ op Longest common part | a="graph" b="grape" | O(n m) | Letters both words share, in order
int lcs(string a, string b) {
    clear();
    for (int i = 1; i <= a.length(); i++) {
        for (int j = 1; j <= b.length(); j++) {
            if (a[i - 1] == b[j - 1]) {
                table[i][j] = table[i - 1][j - 1] + 1;
            } else {
                table[i][j] = max(table[i - 1][j], table[i][j - 1]);
            }
        }
    }
    return table[a.length()][b.length()];
}

//@ op Grid paths | rows=6 cols=7 | O(n m) | Ways to walk to each square going right or down
int gridPaths(int rows, int cols) {
    clear();
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            if (i == 0 || j == 0) {
                table[i][j] = 1;
            } else {
                table[i][j] = table[i - 1][j] + table[i][j - 1];
            }
        }
    }
    return table[rows - 1][cols - 1];
}

int main() {
    cout << editDistance("stack", "track") << lcs("graph", "grape") << " " << gridPaths(6, 7);
    return 0;
}
