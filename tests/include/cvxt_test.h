#ifndef CVXT_TEST_H
#define CVXT_TEST_H

#include <stdio.h>

/* ---- state ---- */

struct cvxt_test
{
    int total;
    int passed;
    int failed;
    int empty;
    int total_checks;
    int checks_failed;
    const char *current;
};

struct cvxt_result
{
    int passed;
    int failed;
    int empty;
};

/* ---- macros ---- */

/* Record a failed check without aborting. */
#define CVXTEST(t, cond) \
    do \
    { \
        (t)->total_checks++; \
        if (!(cond)) \
        { \
            fprintf(stderr, "    FAIL  %s:%d  (%s)\n", __FILE__, __LINE__, #cond); \
            (t)->checks_failed++; \
        } \
    } while (0)

/* Run a test function, print PASS / FAIL, update counters. */
#define CVXT_RUN(t, fn) \
    do \
    { \
        (t)->current = #fn; \
        (t)->total_checks = 0; \
        (t)->checks_failed = 0; \
        (t)->total++; \
        fn(t); \
        if ((t)->total_checks == 0) \
        { \
            printf("    EMPTY %s\n", #fn); \
            (t)->empty++; \
        } \
        else if ((t)->checks_failed == 0) \
        { \
            printf("    PASS  %s\n", #fn); \
            (t)->passed++; \
        } \
        else \
        { \
            printf("    FAIL  %s  (%d check(s) failed)\n", #fn, (t)->checks_failed); \
            (t)->failed++; \
        } \
    } while (0)

/* Print a summary line and return a cvxt_result with passed and failed counts. */
#define CVXT_SUMMARY(t) \
    (printf("  %d/%d passed", (t)->passed, (t)->total), \
     (t)->empty ? printf(", %d empty", (t)->empty) : 0, \
     (t)->failed ? printf(", %d failed", (t)->failed) : 0, printf("\n"), \
     (struct cvxt_result){ .passed = (t)->passed, .failed = (t)->failed, .empty = (t)->empty })

#define CVX_EVAL(...) CVX_EVAL6(CVX_EVAL6(CVX_EVAL6(CVX_EVAL6(CVX_EVAL6(CVX_EVAL6(__VA_ARGS__))))))
#define CVX_EVAL6(...) __VA_ARGS__
#define CVX_PARENS ()

#define CVX_FOR_EACH(t, ...) __VA_OPT__(CVX_EVAL(CVX_FOR_EACH_HELPER(t, __VA_ARGS__)))

#define CVX_FOR_EACH_HELPER(t, current, ...) \
    CVXT_RUN(&(t), current); \
    __VA_OPT__(CVX_FOR_EACH_AGAIN CVX_PARENS(t, __VA_ARGS__))

#define CVX_FOR_EACH_AGAIN() CVX_FOR_EACH_HELPER

#define CVXT_SUITE(name, ...) \
    struct cvxt_result name(void) \
    { \
        struct cvxt_test t = { 0 }; \
        printf("  %s:\n", #name); \
        CVX_FOR_EACH(t, __VA_ARGS__) \
        return CVXT_SUMMARY(&t); \
    }

#define CVXT_MAIN(name, ...) \
    int main(void) \
    { \
        printf("\nTests for %s\n", #name); \
        struct cvxt_result (*tests[])(void) = { \
            __VA_ARGS__, \
        }; \
        size_t count = sizeof(tests) / sizeof(tests[0]); \
        int total_passed = 0; \
        int total_failed = 0; \
        int total_empty = 0; \
        for (size_t i = 0; i < count; i++) \
        { \
            struct cvxt_result r = tests[i](); \
            total_passed += r.passed; \
            total_failed += r.failed; \
            total_empty += r.empty; \
        } \
        printf("Total: %d passed, %d empty, %d failed\n", total_passed, total_empty, \
               total_failed); \
        return total_failed != 0; \
    }

#endif /* CVXT_TEST_H */
