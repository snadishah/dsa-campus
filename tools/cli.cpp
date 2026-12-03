// cli.cpp - our C++ machine in a terminal: ./build/run file.cpp [--steps]
#include <cstdio>
#include "../engine/vm/vm.h"

int main(int argc, char** argv) {
    if (argc < 2) { printf("usage: run file.cpp [--steps]\n"); return 2; }
    FILE* f = fopen(argv[1], "rb");
    if (!f) { printf("cannot open %s\n", argv[1]); return 2; }
    Str src;
    for (int c = fgetc(f); c != EOF; c = fgetc(f)) src += (char)c;
    fclose(f);
    Vm vm;
    bool ok = vm.load(src) && vm.run("main()");
    if (argc > 2) for (const Step& s : vm.steps) if (s.line) printf("%4d  %s\n", s.line, s.note.c());
    printf("%s", vm.output.c());
    if (!ok) { fprintf(stderr, "\nline %d: %s\n", vm.problem.line, vm.problem.text.c()); return 1; }
    return 0;
}
