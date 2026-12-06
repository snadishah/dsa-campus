//@ name Stack: infix to postfix
//@ family linear
//@ about A stack turns a sum written the normal way, a+b*c, into postfix, abc*+, which a computer can work out from left to right. It can also turn a word around.
//@ used Calculators, compilers that read your formulas, undo
//@ view stack items top
#include <iostream>
using namespace std;

const int MAX = 10;
char items[MAX];
int top = -1;

void push(char item) {
    if (top == MAX - 1) {
        cout << "Stack is full" << endl;
        return;
    }
    top++;
    items[top] = item;
}

char pop() {
    if (top == -1) {
        return '?';
    }
    char item = items[top];
    top--;
    return item;
}

// * and / are stronger than + and -
int strength(char op) {
    if (op == '*' || op == '/') {
        return 2;
    }
    if (op == '+' || op == '-') {
        return 1;
    }
    return 0;
}

//@ op Infix to postfix | code="a+b*(c-d)" | O(n) | An operator waits on the stack until a weaker one comes
string toPostfix(string code) {
    top = -1;
    string out = "";
    for (int i = 0; i < code.length(); i++) {
        char c = code[i];
        if (c == '(') {
            push(c);
        } else if (c == ')') {
            while (top != -1 && items[top] != '(') {
                out += pop();
            }
            pop();
        } else if (c == '+' || c == '-' || c == '*' || c == '/') {
            while (top != -1 && strength(items[top]) >= strength(c)) {
                out += pop();
            }
            push(c);
        } else {
            out += c;
        }
    }
    while (top != -1) {
        out += pop();
    }
    cout << out << endl;
    return out;
}

//@ op Reverse a word | code="stack" | O(n) | Push every letter, then pop them all
string reverseWord(string code) {
    top = -1;
    for (int i = 0; i < code.length(); i++) {
        push(code[i]);
    }
    string out = "";
    while (top != -1) {
        out += pop();
    }
    cout << out << endl;
    return out;
}

int main() {
    toPostfix("a+b*(c-d)");
    toPostfix("(a+b)*c-d/e");
    reverseWord("stack");
    return 0;
}
