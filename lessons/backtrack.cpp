//@ name Backtracking
//@ family recursion
//@ about Build an answer one choice at a time. When an answer is complete, take the last choice back and try the next one. The Calls picture shows the tree of all choices.
//@ used Puzzles such as Sudoku, timetables, trying every password of a given form
//@ open calls
#include <iostream>
using namespace std;

int chosen[6];

void subsetsFrom(int i, int n) {
    if (i == n) {
        cout << "{";
        for (int k = 0; k < n; k++) {
            if (chosen[k] == 1) {
                cout << " " << k + 1;
            }
        }
        cout << " } ";
        return;
    }
    chosen[i] = 0;
    subsetsFrom(i + 1, n);
    chosen[i] = 1;
    subsetsFrom(i + 1, n);
    chosen[i] = 0;
}

//@ op All subsets | n=3 | O(2^n) | For every item: leave it out, or take it
void subsets(int n) {
    if (n < 0 || n > 5) {
        cout << "Choose n from 0 to 5" << endl;
        return;
    }
    subsetsFrom(0, n);
    cout << endl;
}

void orders(string done, string rest) {
    if (rest.length() == 0) {
        cout << done << " ";
        return;
    }
    for (int i = 0; i < rest.length(); i++) {
        orders(done + rest[i], rest.substr(0, i) + rest.substr(i + 1));
    }
}

//@ op All orders | letters="abc" | O(n!) | Choose the first letter, then put the rest in every order
void permutations(string letters) {
    if (letters.length() > 4) {
        cout << "Use at most 4 letters" << endl;
        return;
    }
    orders("", letters);
    cout << endl;
}

int main() {
    subsets(3);
    permutations("abc");
    return 0;
}
