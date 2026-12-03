//@ name Your own code
//@ family lab
//@ about Write C++ and press Run. The campus draws whatever your pointers build, and stops with a plain explanation if something goes wrong.
#include <iostream>
using namespace std;

struct Node {
    int data;
    Node* next;
    Node(int d) : data(d), next(nullptr) {}
};

int main() {
    Node* head = new Node(10);
    head->next = new Node(20);
    head->next->next = new Node(30);

    // Put 15 between 10 and 20
    Node* extra = new Node(15);
    extra->next = head->next;
    head->next = extra;

    int sum = 0;
    for (Node* p = head; p != nullptr; p = p->next) {
        sum += p->data;
    }
    cout << "Sum: " << sum << endl;

    // Free every node, or it is a memory leak
    while (head != nullptr) {
        Node* old = head;
        head = head->next;
        delete old;
    }
    return 0;
}
