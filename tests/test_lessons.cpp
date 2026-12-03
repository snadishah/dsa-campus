#include "../engine/learn/lesson.h"
#include "../engine/vm/vm.h"
#include "test.h"

// Every operation of every lesson must run without a problem, and undoing it
// must bring back exactly the memory from before.
void testLessons() {
    printf("lessons\n");
    for (int i = 0; i < LESSON_COUNT; i++) {
        Lesson l = readLesson(LESSON_FILES[i].id, LESSON_FILES[i].source);
        CHECK(!l.name.empty() && !l.family.empty() && !l.about.empty() && !l.ops.empty());
        Vm vm;
        if (!vm.load(l.source)) { printf("  %s line %d: %s\n", l.id.c(), vm.problem.line, vm.problem.text.c()); CHECK(false); continue; }
        for (int q = 0; q < l.quiet.size(); q++) { CHECK(vm.findFunc(l.quiet[q].c()) != nullptr); vm.hushed[names.id(l.quiet[q])] = l.quietNote[q]; }
        if (!l.setup.empty()) CHECK(vm.run(l.setup + "()", true));
        for (const Op& op : l.ops) {
            Str call = op.func + "(";
            for (int k = 0; k < op.params.size(); k++) {
                const OpParam& p = op.params[k];
                call += text(k ? ", " : "", p.quoted ? "\"" : p.letter ? "'" : "", p.value, p.quoted ? "\"" : p.letter ? "'" : "");
            }
            call += ")";
            int start = vm.at;
            Vec<Cell> before = vm.mem.cells;
            bool ok = vm.run(call);
            if (!ok) printf("  %s %s line %d: %s\n", l.id.c(), call.c(), vm.problem.line, vm.problem.text.c());
            CHECK(ok);
            CHECK(vm.steps.size() > start + 2);
            vm.seek(vm.steps.size() - 1);
            vm.seek(start);
            bool same = true;
            for (int c = 0; c < before.size(); c++) same = same && before[c].kind == vm.mem.cells[c].kind && before[c].i == vm.mem.cells[c].i;
            CHECK(same);
            vm.seek(vm.steps.size() - 1);
        }
    }
}
