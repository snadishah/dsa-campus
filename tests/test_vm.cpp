#include "../engine/vm/vm.h"
#include "test.h"

static Str runMain(const char* code) {
    Vm vm;
    if (!vm.load(code) || !vm.run("main()")) return text("line ", vm.problem.line, ": ", vm.problem.text);
    return vm.output;
}
static bool gives(const char* code, const char* want) {
    Str got = runMain(code);
    if (got != want) printf("  got:  %s\n  want: %s\n", got.c(), want);
    return got == want;
}
static bool fails(const char* code, int line, const char* words) {
    Str got = runMain(code);
    bool ok = got.startsWith(text("line ", line, ":").c()) && got.find(words) >= 0;
    if (!ok) printf("  got:  %s\n  want: line %d ... %s\n", got.c(), line, words);
    return ok;
}

void testVm() {
    printf("the C++ machine\n");
    CHECK(gives("int main(){ int a=7,b=2; cout<<a/b<<\" \"<<a%b<<\" \"<<a*b-1<<\" \"<<7/2.0<<endl; }", "3 1 13 3.5\n"));
    CHECK(gives("#include <iostream>\nusing namespace std;\nint f(int n){ if(n<=1) return 1; return n*f(n-1);} int main(){ cout<<f(10); return 0; }", "3628800"));
    CHECK(gives("int main(){ int s=0; for(int i=0;i<5;i++){ if(i==3) continue; s+=i; } int k=0; while(true){ if(++k>4) break; } do { s--; } while(s>5); cout<<s<<k; }", "55"));
    CHECK(gives("void sw(int& a,int& b){int t=a;a=b;b=t;} void no(int a){a=99;} int main(){int x=1,y=2; sw(x,y); no(x); swap(x,y); sw(x,y); cout<<x<<y;}", "21"));
    CHECK(gives("int main(){ int a[5]={5,3,1}; int n=5; for(int i=0;i<n;i++) cout<<a[i]<<' '; int* p=a+1; *p=8; p++; *p=9; cout<<a[1]<<a[2]<<p-a; }", "5 3 1 0 0 892"));
    CHECK(gives("int sum(int a[], int n){ int s=0; for(int i=0;i<n;i++) s+=a[i]; return s;} int main(){ int a[]={1,2,3,4}; cout<<sum(a, sizeof(a)/sizeof(a[0])); }", "10"));
    CHECK(gives("const int N=3; int g[N][N]={{1,2,3},{4,5,6},{7,8,9}}; int tr(int m[][N]){return m[0][0]+m[1][1]+m[2][2];} int main(){ g[1][2]=60; cout<<tr(g)<<g[1][2]; }", "1560"));
    CHECK(gives("int main(){ int** m=new int*[2]; for(int i=0;i<2;i++){ m[i]=new int[3]; for(int j=0;j<3;j++) m[i][j]=i*j; } cout<<m[1][2]; for(int i=0;i<2;i++) delete[] m[i]; delete[] m; }", "2"));
    CHECK(gives("int main(){ string s=\"ab\"; s+=\"cd\"; s=s+'e'; cout<<s<<s.length()<<s[1]<<(s==\"abcde\")<<s.substr(1,2); char c='a'; c=c+1; cout<<c<<(int)c<<(c>='a'&&c<='z'); }", "abcde5b1bcb981"));
    CHECK(gives("int main(){ char w[]=\"hey\"; int n=0; while(w[n]!='\\0') n++; cout<<w<<n; }", "hey3"));
    CHECK(gives("int main(){ int x=2; switch(x){ case 1: cout<<\"a\"; break; case 2: cout<<\"b\"; case 3: cout<<\"c\"; break; default: cout<<\"d\"; } cout<<(x>1?\"y\":\"n\"); }", "bcy"));
    CHECK(gives("struct P{int x; int y;}; int main(){ P a={1,2}; P b=a; b.x=9; P* q=&a; q->y=5; cout<<a.x<<a.y<<b.x<<b.y; }", "1592"));
    CHECK(gives("bool t(){cout<<\"T\"; return true;} int main(){ if(false && t()) cout<<1; if(true || t()) cout<<2; if(!t()) cout<<3; }", "2T"));
    const char* list = R"(
class Node { public: int data; Node* next; Node(int d) { data = d; next = NULL; } };
class LinkedList {
    Node* head; int count;
public:
    LinkedList() : head(nullptr), count(0) {}
    ~LinkedList() { while (head != nullptr) { Node* t = head; head = head->next; delete t; } cout << "gone"; }
    void add(int v);
    int size() const { return count; }
    void reverse() {
        Node *prev = nullptr, *cur = head;
        while (cur) { Node* nxt = cur->next; cur->next = prev; prev = cur; cur = nxt; }
        head = prev;
    }
    void show() { for (Node* p = head; p != nullptr; p = p->next) cout << p->data << " "; }
};
void LinkedList::add(int v) {
    Node* n = new Node(v);
    if (head == nullptr) { head = n; } else { Node* p = head; while (p->next) p = p->next; p->next = n; }
    count++;
}
int main() { LinkedList l; l.add(1); l.add(2); l.add(3); l.reverse(); l.show(); cout << l.size(); return 0; }
)";
    CHECK(gives(list, "3 2 1 3gone"));
    {
        Vm vm;
        CHECK(vm.load(list) && vm.run("main()"));
        vm.seek(vm.steps.size() - 1);
        CHECK(vm.mem.byAddress.size() == 0);            // the destructor freed every node
        int end = vm.steps.size() - 1;
        vm.seek(0);
        CHECK(vm.mem.byAddress.size() == 0 && vm.mem.now == vm.steps[0].changes);
        vm.seek(end / 2);
        Vec<Cell> half = vm.mem.cells;
        vm.seek(end); vm.seek(3); vm.seek(end / 2);     // time travel ends in the same state
        bool same = true;
        for (int i = 0; i < half.size(); i++) same = same && half[i].kind == vm.mem.cells[i].kind && half[i].i == vm.mem.cells[i].i;
        CHECK(same);
    }
    // the mistakes students really make
    CHECK(fails("struct N{int v; N* next;};\nint main(){\n N* p = nullptr;\n p->v = 3;\n}", 4, "null"));
    CHECK(fails("int main(){\n int* p = new int(4);\n delete p;\n cout << *p;\n}", 4, "already deleted"));
    CHECK(fails("int main(){\n int* p = new int(4);\n delete p;\n delete p;\n}", 4, "already deleted"));
    CHECK(fails("int main(){\n int* p = new int[4];\n delete p;\n}", 3, "delete[]"));
    CHECK(fails("int main(){\n int a[3] = {1,2,3};\n cout << a[3];\n}", 3, "outside the array"));
    CHECK(fails("int main(){\n int* a = new int[3];\n a[5] = 1;\n}", 3, "outside the array"));
    CHECK(fails("void f(int a[]){\n a[9] = 1;\n}\nint main(){ int b[4]; int c[20]; f(b); }", 2, "outside the array"));
    CHECK(fails("int main(){\n int x;\n cout << x;\n}", 3, "before it was given a value"));
    CHECK(fails("int main(){\n while(true) { }\n}", 2, "steps"));
    CHECK(fails("int f(int n){ return f(n+1); }\nint main(){ f(1); }", 1, "base case"));
    CHECK(fails("int main(){\n int count = 0;\n cuont = 5;\n}", 3, "Did you mean count"));
    CHECK(fails("int main(){\n int x = 5\n int y = 6;\n}", 2, "There should be a ;"));
    CHECK(fails("int main(){\n vector<int> v;\n}", 2, "build it yourself"));
    CHECK(fails("struct N{int key; N* left;};\nint main(){\n N n;\n n.lef = nullptr;\n}", 4, "Did you mean left"));
    CHECK(fails("int main(){\n int z = 0;\n cout << 5 / z;\n}", 3, "divides by zero"));
    CHECK(fails("int f(int x){\n if (x > 5) return 1;\n}\nint main(){ f(2); }", 3, "without a return"));
    CHECK(fails("int f(int a, int b){ return a; }\nint main(){\n f(1);\n}", 3, "takes 2 values"));
    CHECK(fails("struct N{int v;};\nint main(){\n N* p = new N();\n int x = p;\n}", 4, "cannot be used as a int"));
    CHECK(fails("int main(){\n int x = 4;\n if (x > 3) {\n  x = 2;\n}", 1, "never closed"));
    {
        Vm vm;
        CHECK(vm.load("struct N{int v; N* next; N(int x):v(x),next(nullptr){}}; N* head=nullptr; void add(int x){ N* n=new N(x); n->next=head; head=n; } void lose(){ head = head->next; }"));
        CHECK(vm.run("add(5)") && vm.at < vm.steps.size() - 1);
        vm.seek(vm.steps.size() - 1);
        int afterOne = vm.at;
        CHECK(vm.run("add(6)"));
        vm.seek(vm.steps.size() - 1);
        CHECK(vm.run("lose()"));
        vm.seek(vm.steps.size() - 1);
        Vec<char> m = vm.reachable();
        CHECK(m[0] == 1 && m[1] == 0);                  // node 6 was leaked
        vm.seek(afterOne);
        CHECK(vm.run("add(7)"));                        // a new future replaces the old one
        vm.seek(vm.steps.size() - 1);
        CHECK(vm.mem.blocks.size() == 2 && vm.mem.cells[vm.mem.blocks[1].addr].i == 7);
        bool said = false;
        for (Step& s : vm.steps) said = said || s.note == "Make a new N holding 7. `n` points at it.";
        CHECK(said);
    }
    {
        Vm vm;
        vm.load("int find(int a[], int n, int key){ int lo = 0, hi = n - 1; while (lo <= hi) { int mid = (lo + hi) / 2; if (a[mid] == key) return mid; if (a[mid] < key) lo = mid + 1; else hi = mid - 1; } return -1; } int a[5] = {1,3,5,7,9};");
        CHECK(vm.run("find(a, 5, 7)"));
        bool said = false;
        for (Step& s : vm.steps) said = said || s.note == "`a[mid] < key` is `5 < 7`: true. Do the next part.";
        CHECK(said);
        CHECK(vm.steps.back().note == "`find` is finished. The answer is 3.");
    }
}
