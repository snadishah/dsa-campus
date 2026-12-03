//@ name Recursion
//@ family recursion
//@ about A function that calls itself on a smaller problem until it is trivial. Open the Calls picture to see every call as a tree.
//@ used Folders inside folders, tree algorithms, divide and conquer
//@ open calls
#include <iostream>
using namespace std;

//@ op Factorial | n=5 | O(n) | One call waits for the next
int factorial(int n) {
    if (n <= 1) {
        return 1;
    }
    int rest = factorial(n - 1);
    return n * rest;
}

//@ op Fibonacci | n=5 | O(2^n) | Look how often the same question is asked
int fib(int n) {
    if (n <= 1) {
        return n;
    }
    int a = fib(n - 1);
    int b = fib(n - 2);
    return a + b;
}

int memo[20];

//@ op Fibonacci with memory | n=7 | O(n) | Write each answer down once
int fastFib(int n) {
    if (n <= 1) {
        return n;
    }
    if (memo[n] != 0) {
        return memo[n];
    }
    memo[n] = fastFib(n - 1) + fastFib(n - 2);
    return memo[n];
}

//@ op Greatest common divisor | a=48 b=18 | O(log n) | Euclid, about 300 BC
int gcd(int a, int b) {
    if (b == 0) {
        return a;
    }
    return gcd(b, a % b);
}

//@ op Power | base=3 exponent=10 | O(log n) | Halve the exponent
int power(int base, int exponent) {
    if (exponent == 0) {
        return 1;
    }
    int half = power(base, exponent / 2);
    if (exponent % 2 == 0) {
        return half * half;
    }
    return half * half * base;
}

int main() {
    cout << factorial(5) << " " << fib(7) << " " << fastFib(15) << " " << gcd(48, 18) << " " << power(3, 10);
    return 0;
}
