//@ name Array
//@ family linear
//@ about Values sit side by side in memory, so a[i] is found with one sum: start + i. Adding or removing in the middle is slow because everything after it has to move.
//@ used Pixels in an image, samples in a sound, the seats of a cinema
//@ edit a n
//@ view boxes a n
#include <iostream>
using namespace std;

const int MAX = 12;
int a[MAX] = {14, 8, 23, 5, 31, 17, 42};
int n = 7;

//@ op Give a room to | index=2 value=99 | O(n) | Make room, then drop the value in
void insertAt(int index, int value) {
    if (n == MAX) {
        cout << "The array is full: all " << MAX << " rooms are used." << endl;
        return;
    }
    if (index < 0 || index > n) {
        cout << "Room " << index << " is not allowed. Use 0 to " << n << "." << endl;
        return;
    }
    for (int i = n; i > index; i--) {
        a[i] = a[i - 1];
    }
    a[index] = value;
    n++;
}

//@ op Empty a room | index=3 | O(n) | Everything after it moves one place left
void deleteAt(int index) {
    if (index < 0 || index >= n) {
        cout << "Room " << index << " is empty. Use 0 to " << n - 1 << "." << endl;
        return;
    }
    for (int i = index; i < n - 1; i++) {
        a[i] = a[i + 1];
    }
    n--;
}

//@ op Who lives here? | key=31 | O(n) | Look at each value in turn
int linearSearch(int key) {
    for (int i = 0; i < n; i++) {
        if (a[i] == key) {
            return i;
        }
    }
    return -1;
}

//@ op Turn the corridor around | | O(n) | Swap from both ends until they meet
void reverse() {
    int left = 0;
    int right = n - 1;
    while (left < right) {
        swap(a[left], a[right]);
        left++;
        right--;
    }
}

//@ op Find the biggest | | O(n) | Remember the best value so far
int largest() {
    int best = 0;
    for (int i = 1; i < n; i++) {
        if (a[i] > a[best]) {
            best = i;
        }
    }
    return a[best];
}

int main() {
    insertAt(2, 99);
    deleteAt(3);
    cout << linearSearch(31) << " " << largest() << endl;
    reverse();
    for (int i = 0; i < n; i++) cout << a[i] << " ";
    return 0;
}
