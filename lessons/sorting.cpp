//@ name Sorting
//@ family linear
//@ about Six ways to put the same numbers in order. The simple ones compare neighbours, the fast ones split the work in half.
//@ used Search results, leaderboards, making binary search possible
//@ edit a n
//@ fresh
//@ view bars a n
#include <iostream>
using namespace std;

const int MAX = 14;
int a[MAX] = {29, 10, 37, 14, 45, 8, 33, 21, 40, 17};
int n = 10;

//@ op Bubble | | O(n²) | Swap neighbours; the largest floats to the end
void bubbleSort() {
    for (int i = 0; i < n - 1; i++) {
        bool swapped = false;
        for (int j = 0; j < n - 1 - i; j++) {
            if (a[j] > a[j + 1]) {
                swap(a[j], a[j + 1]);
                swapped = true;
            }
        }
        if (!swapped) {
            break;
        }
    }
}

//@ op Selection | | O(n²) | Find the smallest, put it in front
void selectionSort() {
    for (int i = 0; i < n - 1; i++) {
        int least = i;
        for (int j = i + 1; j < n; j++) {
            if (a[j] < a[least]) {
                least = j;
            }
        }
        swap(a[i], a[least]);
    }
}

//@ op Insertion | | O(n²) | Slide each value back to its place, like cards in a hand
void insertionSort() {
    for (int i = 1; i < n; i++) {
        int key = a[i];
        int j = i;
        while (j > 0 && a[j - 1] > key) {
            a[j] = a[j - 1];
            j--;
        }
        a[j] = key;
    }
}

void merge(int left, int mid, int right) {
    int temp[MAX];
    int i = left;
    int j = mid + 1;
    int k = 0;
    while (i <= mid && j <= right) {
        if (a[i] <= a[j]) {
            temp[k++] = a[i++];
        } else {
            temp[k++] = a[j++];
        }
    }
    while (i <= mid) temp[k++] = a[i++];
    while (j <= right) temp[k++] = a[j++];
    for (int m = 0; m < k; m++) {
        a[left + m] = temp[m];
    }
}

void mergeSortRange(int left, int right) {
    if (left >= right) {
        return;
    }
    int mid = (left + right) / 2;
    mergeSortRange(left, mid);
    mergeSortRange(mid + 1, right);
    merge(left, mid, right);
}

//@ op Merge | | O(n log n) | Sort each half, then zip them together
void mergeSort() {
    mergeSortRange(0, n - 1);
}

int partition(int left, int right) {
    int pivot = a[right];
    int i = left - 1;
    for (int j = left; j < right; j++) {
        if (a[j] <= pivot) {
            i++;
            swap(a[i], a[j]);
        }
    }
    swap(a[i + 1], a[right]);
    return i + 1;
}

void quickSortRange(int left, int right) {
    if (left < right) {
        int p = partition(left, right);
        quickSortRange(left, p - 1);
        quickSortRange(p + 1, right);
    }
}

//@ op Quick | | O(n log n) | Smaller on the left of the pivot, bigger on the right
void quickSort() {
    quickSortRange(0, n - 1);
}

//@ op Counting | | O(n + k) | Count each value; no comparing at all
void countingSort() {
    int count[50] = {0};
    for (int i = 0; i < n; i++) {
        count[a[i]]++;
    }
    int k = 0;
    for (int value = 0; value < 50; value++) {
        while (count[value] > 0) {
            a[k++] = value;
            count[value]--;
        }
    }
}

int main() {
    quickSort();
    for (int i = 0; i < n; i++) cout << a[i] << " ";
    return 0;
}
