//@ name Check brackets with a stack
//@ topic stack
//@ level 2
//@ about Write `balanced`. It returns true if every bracket of `text` is closed by the right one, in the right order. Use `push` and `pop`.
//@ hint Push every opening bracket. For a closing one: the stack must not be empty, and what you pop must fit. At the end the stack must be empty.
//@ view stack items top
//@ try balanced($)
//@ letters ( ) [ ]
#include <iostream>
using namespace std;

const int MAX = 20;
char items[MAX];
int top = -1;

void push(char item) {
    top++;
    items[top] = item;
}
char pop() {
    char item = items[top];
    top--;
    return item;
}
bool isEmpty() {
    return top == -1;
}

//@ write balanced
//@ op balanced | text="([])"
bool balanced(string text) {
    top = -1;
    for (int i = 0; i < text.length(); i++) {
        char c = text[i];
        if (c == '(' || c == '[') {
            push(c);
        } else {
            if (isEmpty()) {
                return false;
            }
            char open = pop();
            if (c == ')' && open != '(') {
                return false;
            }
            if (c == ']' && open != '[') {
                return false;
            }
        }
    }
    return isEmpty();
}

int main() {
    return 0;
}
