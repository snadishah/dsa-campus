#include "test.h"
int checks = 0, failures = 0;
void testStructures();
void testVm();
void testLessons();
void testGames();
void testViva();
void testCampus();
void testTours();
void testPictures();
void testPractice();
void testExercises();
int main() {
    setvbuf(stdout, nullptr, _IOLBF, 0);
    testStructures();
    testVm();
    testLessons();
    testGames();
    testViva();
    testCampus();
    testTours();
    testPictures();
    testPractice();
    testExercises();
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
