//@ name Stack: calculator
//@ family linear
//@ about In postfix, 2 3 * means 2 times 3. Numbers wait on a stack until an operator needs them. The same stack turns a number into binary.
//@ used Pocket calculators, the Java virtual machine, printing a number in any base
//@ view stack items top
#include <iostream>
using namespace std;

const int MAX = 10;
int items[MAX];
int top = -1;

void push(int item) {
    if (top == MAX - 1) {
        cout << "Stack is full" << endl;
        return;
    }
    top++;
    items[top] = item;
}

int pop() {
    if (top == -1) {
        cout << "Stack is empty" << endl;
        return 0;
    }
    int item = items[top];
    top--;
    return item;
}

//@ op Work out postfix | code="23*54*+" | O(n) | A digit is pushed. An operator pops two numbers and pushes the answer
int evaluate(string code) {
    top = -1;
    for (int i = 0; i < code.length(); i++) {
        char c = code[i];
        if (c >= '0' && c <= '9') {
            push(c - '0');
        } else if (c == '+' || c == '-' || c == '*' || c == '/') {
            int right = pop();
            int left = pop();
            if (c == '+') {
                push(left + right);
            } else if (c == '-') {
                push(left - right);
            } else if (c == '*') {
                push(left * right);
            } else if (right == 0) {
                cout << "Cannot divide by 0" << endl;
                return 0;
            } else {
                push(left / right);
            }
        }
    }
    int answer = pop();
    cout << answer << endl;
    return answer;
}

//@ op Decimal to binary | number=13 | O(log n) | Push the remainders, then pop them in the other order
void toBinary(int number) {
    top = -1;
    if (number < 0) {
        cout << "Give a number of 0 or more" << endl;
        return;
    }
    if (number == 0) {
        push(0);
    }
    while (number > 0) {
        push(number % 2);
        number = number / 2;
    }
    while (top != -1) {
        cout << pop();
    }
    cout << endl;
}

int main() {
    evaluate("23*54*+");
    evaluate("92-3*");
    toBinary(13);
    toBinary(0);
    return 0;
}
