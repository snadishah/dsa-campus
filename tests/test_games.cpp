// Every level is played by the algorithm it teaches. If the algorithm
// cannot get three stars, the level is unfair and the test fails.
#include "../engine/learn/bank.h"
#include "../engine/game/rules.h"
#include "test.h"

void testViva() {
    printf("viva\n");
    for (int i = 0; i < BANK_COUNT; i++) {
        const Question& q = BANK[i];
        for (int a = 0; a < 4; a++) { CHECK(q.options[a] && q.options[a][0]); for (int b = 0; b < a; b++) CHECK(Str(q.options[a]) != Str(q.options[b])); }
        CHECK(q.explain[0] && q.lesson[0]);
    }
    CHECK(BANK_COUNT + TRACE_KINDS <= 80);                                  // the save file keeps 80 of them
    for (int kind = 0; kind < TRACE_KINDS; kind++)
        for (unsigned seed = 1; seed < 40; seed++) {
            Trace t = makeTrace(kind, seed);
            if (t.answer.empty() || t.wrong.size() != 3) printf("%s\n", t.code.c());
            CHECK(!t.answer.empty() && t.wrong.size() == 3 && t.wrong.indexOf(t.answer) < 0);
        }
}

void testGames() {
    printf("games\n");
    CHECK(levelOrder().size() == LEVELS);                                   // no loops: every level can be reached
    for (int level = 0; level < LEVELS; level++)
        for (unsigned seed = 1; seed <= 60; seed++) {
            Game* g = newGame(level, seed * 7919);
            for (int guard = 0; guard < 500 && !g->won && !g->lost; guard++) g->step();
            if (!g->won || g->stars() != 3) printf("  %s seed %u: won %d stars %d moves %d par %d mistakes %d: %s\n", LEVEL_INFO[level].name, seed, g->won, g->stars(), g->moves, g->par, g->mistakes, g->say.c());
            CHECK(g->won && g->stars() == 3 && g->mistakes == 0);
            delete g;
        }
    for (int level = 0; level < LEVELS; level++) {                          // asking for help costs the third star
        Game* g = newGame(level, 4242);
        for (int guard = 0; guard < 500 && !g->won; guard++) g->step();
        g->helped = 1;
        CHECK(g->stars() == 2);
        delete g;
    }
    // and bad play must not win three stars
    ChainGame c(1);
    c.act(ChainGame::TURN);
    CHECK(c.mistakes == 1 && c.lostNode == 1 && c.next[0] == 1);            // the arrow was put back
    YardGame y(5);
    y.leave();
    CHECK(y.mistakes == 1);
    RollsGame r(9);
    for (int i = 0; i < 15 && !r.waiting && !r.lost; i++) r.look(i);
    CHECK(r.lost || r.moves > 4);
    TelegramGame t(3);
    while (!t.won) t.join(t.piles.size() - 1, t.piles.size() - 2);
    CHECK(t.stars() < 3);
}
