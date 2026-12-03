//@ name Stack
//@ family linear
//@ about Last in, first out, like a pile of plates. Only the top can be touched, so every operation is instant.
//@ used Undo in an editor, the back button, every function call your program makes
//@ view stack items top
#include <iostream>
using namespace std;

const int MAX = 10;
char items[MAX];
int top = -1;

//@ op Put a plate on top | item='x' | O(1) | Put one on top
void push(char item) {
    if (top == MAX - 1) {
        cout << "Stack is full" << endl;
        return;
    }
    top++;
    items[top] = item;
}

//@ op Take the top plate | | O(1) | Take the top one off
char pop() {
    if (top == -1) {
        cout << "Stack is empty" << endl;
        return '-';
    }
    char item = items[top];
    top--;
    return item;
}

//@ op Check brackets | code="{[()]}" | O(n) | Every closing bracket must match the top
bool balanced(string code) {
    top = -1;
    for (int i = 0; i < code.length(); i++) {
        char c = code[i];
        if (c == '(' || c == '[' || c == '{') {
            push(c);
        } else {
            char open = pop();
            if (c == ')' && open != '(') return false;
            if (c == ']' && open != '[') return false;
            if (c == '}' && open != '{') return false;
        }
    }
    return top == -1;
}

//@ setup
void setup() {
    push('r');
    push('a');
    push('l');
}

int main() {
    setup();
    cout << pop() << balanced("{[()]}") << balanced("([)]");
    return 0;
}
