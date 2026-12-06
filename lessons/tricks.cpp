//@ name Array techniques
//@ family linear
//@ about Clever ways to walk through an array once instead of again and again: two fingers, a window that slides, a running total.
//@ used The best week of sales, two prices that add up to a budget, cleaning repeated data
//@ edit a n
//@ view boxes a n
#include <iostream>
using namespace std;

const int MAX = 12;
int a[MAX] = {4, -3, 5, -1, 6, -7, 3, 2, -2, 4};
int n = 10;

void fill(int b0, int b1, int b2, int b3, int b4, int b5, int b6, int b7, int b8, int b9) {
    int b[10] = {b0, b1, b2, b3, b4, b5, b6, b7, b8, b9};
    for (int i = 0; i < 10; i++) {
        a[i] = b[i];
    }
    n = 10;
}
//@ quiet Fill the array with numbers in order.
void sortedExample() {
    fill(2, 3, 5, 8, 11, 14, 17, 21, 26, 30);
}
//@ quiet Fill the array with gains and losses.
void mixedExample() {
    fill(4, -3, 5, -1, 6, -7, 3, 2, -2, 4);
}
//@ quiet Fill the array with sorted numbers that repeat.
void repeatExample() {
    fill(1, 1, 2, 4, 4, 4, 7, 8, 8, 9);
}
//@ quiet Fill the array with the colours 0, 1 and 2, mixed up.
void flagExample() {
    fill(2, 0, 1, 2, 1, 0, 0, 2, 1, 0);
}
//@ quiet Fill the array with votes.
void voteExample() {
    fill(3, 7, 3, 3, 5, 3, 7, 3, 3, 1);
}

//@ op Pair with a sum | sum=25 | O(n) | One finger at each end; move the finger that helps
void pairSum(int sum) {
    sortedExample();
    int left = 0;
    int right = n - 1;
    while (left < right) {
        int total = a[left] + a[right];
        if (total == sum) {
            cout << a[left] << " + " << a[right] << " = " << sum << endl;
            return;
        }
        if (total < sum) {
            left++;
        } else {
            right--;
        }
    }
    cout << "No pair adds up to " << sum << endl;
}

//@ op Best part (Kadane) | | O(n) | Keep a running sum, and start again when it drops below zero
int kadane() {
    mixedExample();
    int most = a[0];
    int sum = 0;
    int from = 0;
    int start = 0;
    int end = 0;
    for (int i = 0; i < n; i++) {
        sum += a[i];
        if (sum > most) {
            most = sum;
            start = from;
            end = i;
        }
        if (sum < 0) {
            sum = 0;
            from = i + 1;
        }
    }
    cout << "Boxes " << start << " to " << end << " add up to " << most << endl;
    return most;
}

//@ op Sliding window | k=3 | O(n) | Add the value that comes in, subtract the one that leaves
int bestWindow(int k) {
    mixedExample();
    if (k < 1 || k > n) {
        cout << "k must be from 1 to " << n << endl;
        return 0;
    }
    int sum = 0;
    for (int i = 0; i < k; i++) {
        sum += a[i];
    }
    int most = sum;
    int start = 0;
    for (int right = k; right < n; right++) {
        sum += a[right] - a[right - k];
        if (sum > most) {
            most = sum;
            start = right - k + 1;
        }
    }
    cout << "The best " << k << " in a row start at box " << start << " and add up to " << most << endl;
    return most;
}

//@ op Running totals | | O(n) | Every box becomes the sum of itself and all boxes before it
void prefixSums() {
    mixedExample();
    for (int i = 1; i < n; i++) {
        a[i] = a[i] + a[i - 1];
    }
}

void reverseRange(int left, int right) {
    while (left < right) {
        swap(a[left], a[right]);
        left++;
        right--;
    }
}

//@ op Rotate | k=3 | O(n) | Three reversals move every value k places to the right
void rotate(int k) {
    if (n == 0) {
        return;
    }
    k = k % n;
    if (k < 0) {
        k = k + n;
    }
    reverseRange(0, n - 1);
    reverseRange(0, k - 1);
    reverseRange(k, n - 1);
}

//@ op Remove duplicates | | O(n) | Keep a value only if it is not the same as the last one kept
int removeDuplicates() {
    repeatExample();
    int k = 1;
    for (int i = 1; i < n; i++) {
        if (a[i] != a[k - 1]) {
            a[k] = a[i];
            k++;
        }
    }
    n = k;
    return n;
}

//@ op Dutch flag | | O(n) | 0 to the left, 2 to the right, in one walk
void dutchFlag() {
    flagExample();
    int lo = 0;
    int mid = 0;
    int hi = n - 1;
    while (mid <= hi) {
        if (a[mid] == 0) {
            swap(a[lo], a[mid]);
            lo++;
            mid++;
        } else if (a[mid] == 1) {
            mid++;
        } else {
            swap(a[mid], a[hi]);
            hi--;
        }
    }
}

//@ op Majority vote | | O(n) | Two different values cancel each other out; the majority is left over
int majority() {
    voteExample();
    int key = a[0];
    int count = 1;
    for (int i = 1; i < n; i++) {
        if (count == 0) {
            key = a[i];
            count = 1;
        } else if (a[i] == key) {
            count++;
        } else {
            count--;
        }
    }
    int seen = 0;
    for (int i = 0; i < n; i++) {
        if (a[i] == key) {
            seen++;
        }
    }
    if (seen * 2 > n) {
        cout << key << " is in more than half of the boxes" << endl;
    } else {
        cout << "No value is in more than half of the boxes" << endl;
    }
    return key;
}

int main() {
    pairSum(25);
    kadane();
    bestWindow(3);
    prefixSums();
    rotate(3);
    for (int i = 0; i < n; i++) cout << a[i] << " ";
    cout << removeDuplicates() << " ";
    dutchFlag();
    for (int i = 0; i < n; i++) cout << a[i] << " ";
    majority();
    return 0;
}
