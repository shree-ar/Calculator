/*
 * test_examprep.c - unit tests for examprep.c
 *
 * A UNIT test checks one small function on its own, from the inside.
 * We call the calculation functions of examprep.c directly and compare
 * what they return with the answer we worked out by hand.
 *
 * Run:  gcc -o test_examprep test_examprep.c && ./test_examprep
 * The Dockerfile also runs these tests while it builds the image,
 * so a broken calculation stops the build.
 */

#include <stdio.h>
#include <string.h>

/* examprep.c has its own main(). A program can only have one main, so we
 * rename it to examprep_main while we include the file, then give the
 * name main back to the test program below. */
#define main examprep_main
#include "examprep.c"
#undef main

static int passed = 0, failed = 0;

/* Compares two decimal numbers. They count as equal if they differ by
 * less than 0.01 (decimal maths is never perfectly exact). */
static void check_number(const char *name, double got, double expected) {
    double diff = got - expected;
    if (diff < 0) {
        diff = -diff;   /* make the difference positive */
    }
    if (diff < 0.01) {
        printf("PASS: %s\n", name);
        passed++;
    } else {
        printf("FAIL: %s -> got %.3f, expected %.3f\n", name, got, expected);
        failed++;
    }
}

/* Compares two pieces of text, for the verdict. strcmp gives 0 when they are the same. */
static void check_text(const char *name, const char *got, const char *expected) {
    if (strcmp(got, expected) == 0) {
        printf("PASS: %s\n", name);
        passed++;
    } else {
        printf("FAIL: %s -> got '%s', expected '%s'\n", name, got, expected);
        failed++;
    }
}

int main(void) {
    /* 1. One ECTS credit is 25 hours, so 7.5 ECTS = 187.5 hours */
    check_number("course hours for 7.5 ECTS", course_hours(7.5), 187.5);

    /* 2. 11 of 14 weeks missing: 187.5 x 11 / 14 = 147.32 hours */
    check_number("hours left, 11 of 14 weeks behind", hours_left(7.5, 14, 11), 147.32);

    /* 3. Nothing missed means nothing left to study */
    check_number("hours left, 0 weeks behind", hours_left(7.5, 14, 0), 0.0);

    /* 4. The three goal levels */
    check_number("goal 1 = 30%", goal_share(1), 0.30);
    check_number("goal 2 = 60%", goal_share(2), 0.60);
    check_number("goal 3 = 100%", goal_share(3), 1.00);

    /* 5. Hours per day: 147.32 x 0.6 / 30 = 2.95 */
    check_number("hours per day, goal 2, 30 days", hours_per_day(7.5, 14, 11, 30, 2), 2.946);

    /* 6. Workload: 2 hours needed of 4 free = 50% */
    check_number("workload 2 of 4 hours", workload(2, 4), 0.50);

    /* 7. Verdicts, including the exact borders 70% and 100% */
    check_text("verdict at 50%", verdict(0.50), "ON TRACK");
    check_text("verdict exactly 70%", verdict(0.70), "ON TRACK");
    check_text("verdict at 85%", verdict(0.85), "TIGHT");
    check_text("verdict exactly 100%", verdict(1.00), "TIGHT");
    check_text("verdict at 123%", verdict(1.23), "AT RISK");

    printf("\n%d passed, %d failed\n", passed, failed);

    /* Exit code 0 only if every test passed (Docker and GitHub Actions read this) */
    if (failed == 0) {
        return 0;
    }
    return 1;
}
