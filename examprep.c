/*
 * Exam prep planner is for all the students who are preparing for exams.
 * It helps them to plan their studies by managing their time. This program
 * helps to calculate the number of hours a student needs to prepare for
 * their exams and lets them know if they are on track with their studies.
 *
 * Motivation:
 *   I created this program for myself, as I am a late arrival student and I
 *   have to quickly prepare for my exam. But, I know this program will help
 *   other students as well.
 *
 * Inputs:
 *   1. ECTS credits                   (more than 0, e.g. 7.5)
 *   2. total course weeks             (at least 1, e.g. 14)
 *   3. weeks not yet studied          (0 to total course weeks, e.g. 11)
 *   4. free hours per day             (more than 0, up to 24, e.g. 4)
 *   5. days until the exam            (at least 1, e.g. 30)
 *   6. goal level                     (1 = just pass, 2 = solid grade, 3 = top grade)
 *
 * How it works:
 *   It lets you know if you are on track by calculating the time it requires
 *   for you to prepare for your exam based on your goals and available free
 *   time to study.
 *   - course hours          = ECTS x 25
 *   - hours still to study  = course hours x weeks not studied / course weeks
 *   - realistic hours       = that x goal % (30%, 60% or 100%)
 *   - hours per day         = realistic hours / days until the exam
 *   - workload              = hours per day / free hours per day (shown as a bar)
 *   - compare hours per day with free hours per day to get the verdict
 *
 * Verdict:
 *   ON TRACK = if you need 70% of your free hours or less
 *   TIGHT    = if you need up to 100%
 *   AT RISK  = if you need more than 100%
 *
 * Usage:
 *   ./examprep                     asks you each question, step by step
 *   ./examprep 7.5 14 11 4 30 2    all six values at once (used by Docker,
 *                                  Kubernetes, the tests and the website)
 *
 * Example output:
 *   Hours to study:  88.4 h (goal: solid grade)
 *   Per day:         2.9 h of your 4.0 free hours
 *   Workload:        [#######---] 74%
 *   Verdict:         TIGHT
 *   Tip:             No days off. Cover the key topics first.
 *
 * Exit codes:
 *   0 = worked
 *   1 = wrong number of inputs or not a number
 *   2 = a value out of range
 */

#include <stdio.h>
#include <stdlib.h>

/* ------------------------------------------------------------------
 * The calculation, split into small functions.
 * Each function does ONE step, so the unit tests (test_examprep.c)
 * can check every step on its own.
 * ------------------------------------------------------------------ */

/* Step 1: total hours of the whole course. In Europe 1 ECTS = 25 hours of work. */
double course_hours(double credits) {
    return credits * 25.0;
}

/* Step 2: hours of the course that the student has not studied yet. */
double hours_left(double credits, double weeks, double behind) {
    return course_hours(credits) * behind / weeks;
}

/* Step 3: how much of the missing work you really need for your goal.
 * 1 = just pass (30%), 2 = solid grade (60%), 3 = top grade (100%). */
double goal_share(int goal) {
    if (goal == 1) return 0.30;
    if (goal == 2) return 0.60;
    return 1.00;
}

/* Step 4: hours you must study every day until the exam. */
double hours_per_day(double credits, double weeks, double behind, double days, int goal) {
    return hours_left(credits, weeks, behind) * goal_share(goal) / days;
}

/* Step 5: workload = how much of your free time the studying takes (0.74 = 74%). */
double workload(double per_day, double free_hours) {
    return per_day / free_hours;
}

/* Step 6: the verdict, based on the workload. */
const char *verdict(double load) {
    if (load <= 0.70) return "ON TRACK";
    if (load <= 1.00) return "TIGHT";
    return "AT RISK";
}

/* A short tip that matches the verdict. */
const char *tip(double load) {
    if (load <= 0.70) return "You are fine. Keep a steady pace.";
    if (load <= 1.00) return "No days off. Cover the key topics first.";
    return "Lower your goal or find more free hours.";
}

/* The name of the goal, for the output. */
const char *goal_name(int goal) {
    if (goal == 1) return "just pass";
    if (goal == 2) return "solid grade";
    return "top grade";
}

/* Draws the workload as a bar of 10 blocks, each block = 10%. */
void print_bar(double load) {
    int filled = (int)(load * 10 + 0.5);   /* round to the nearest block */
    if (filled > 10) filled = 10;           /* more than 100% = full bar */
    printf("[");
    for (int i = 0; i < 10; i++) {
        if (i < filled) printf("#");
        else printf("-");
    }
    printf("] %.0f%%\n", load * 100);
}

int main(int argc, char *argv[]) {
    /* The six answers as text. They come either from the command line
     * or from the questions below. */
    char answers[6][64];
    char *in[6];

    if (argc == 1) {
        /* No inputs typed after the program name: ask the user, step by step. */
        const char *questions[6] = {
            "Credits (ECTS)?        ",
            "Course length (weeks)? ",
            "Weeks behind?          ",
            "Free hours per day?    ",
            "Days to exam?          ",
            "Goal [1 pass | 2 solid | 3 top]? "
        };
        printf("Exam Prep Planner\n");
        for (int i = 0; i < 6; i++) {
            printf("%s", questions[i]);
            fflush(stdout);
            if (scanf("%63s", answers[i]) != 1) {
                printf("Error: no answer given.\n");
                return 1;
            }
            in[i] = answers[i];
        }
        printf("\n");
    } else if (argc == 7) {
        /* All six inputs typed at once: use them directly. */
        for (int i = 0; i < 6; i++) {
            in[i] = argv[i + 1];
        }
    } else {
        printf("Usage: ./examprep credits weeks behind free_hours days goal\n");
        return 1;
    }

    /* In this part, we are checking that every input is a valid and in its range. */
    double credits, weeks, behind, free_hours, days;
    int goal;

    /* 1. Credits: must be a number, more than 0 */
    if (sscanf(in[0], "%lf", &credits) != 1) {
        printf("Error: credits must be a number.\n");
        return 1;
    }
    if (credits <= 0) {
        printf("Error: credits must be more than 0.\n");
        return 2;
    }

    /* 2. Course weeks: must be a number, at least 1 */
    if (sscanf(in[1], "%lf", &weeks) != 1) {
        printf("Error: course weeks must be a number.\n");
        return 1;
    }
    if (weeks < 1) {
        printf("Error: course weeks must be at least 1.\n");
        return 2;
    }

    /* 3. Weeks behind: must be a number, between 0 and the course weeks */
    if (sscanf(in[2], "%lf", &behind) != 1) {
        printf("Error: weeks behind must be a number.\n");
        return 1;
    }
    if (behind < 0 || behind > weeks) {
        printf("Error: weeks behind must be between 0 and the course weeks.\n");
        return 2;
    }

    /* 4. Free hours per day: must be a number, more than 0 and at most 24 */
    if (sscanf(in[3], "%lf", &free_hours) != 1) {
        printf("Error: free hours must be a number.\n");
        return 1;
    }
    if (free_hours <= 0 || free_hours > 24) {
        printf("Error: free hours must be more than 0 and at most 24.\n");
        return 2;
    }

    /* 5. Days until the exam: must be a number, at least 1 */
    if (sscanf(in[4], "%lf", &days) != 1) {
        printf("Error: days until the exam must be a number.\n");
        return 1;
    }
    if (days < 1) {
        printf("Error: days until the exam must be at least 1.\n");
        return 2;
    }

    /* 6. Goal: must be a whole number 1, 2 or 3 */
    if (sscanf(in[5], "%d", &goal) != 1) {
        printf("Error: goal must be a number (1, 2 or 3).\n");
        return 1;
    }
    if (goal < 1 || goal > 3) {
        printf("Error: goal must be 1, 2 or 3.\n");
        return 2;
    }

    /* All inputs are fine: do the calculation step by step. */
    double total_hours = hours_left(credits, weeks, behind) * goal_share(goal);
    double per_day = hours_per_day(credits, weeks, behind, days, goal);
    double load = workload(per_day, free_hours);

    /* Print the result. */
    printf("Hours to study:  %.1f h (goal: %s)\n", total_hours, goal_name(goal));
    printf("Per day:         %.1f h of your %.1f free hours\n", per_day, free_hours);
    printf("Workload:        ");
    print_bar(load);
    printf("Verdict:         %s\n", verdict(load));
    printf("Tip:             %s\n", tip(load));
    return 0;
}
