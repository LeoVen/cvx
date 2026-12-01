#ifndef CVXB_BENCH_H
#define CVXB_BENCH_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* ---- config ---- */

/* Untimed samples run before measuring. */
#ifndef CVXB_WARMUP
#define CVXB_WARMUP 200
#endif
/* Timed samples. */
#ifndef CVXB_SAMPLES
#define CVXB_SAMPLES 1000
#endif

/* ---- state ---- */

struct cvxb_bench
{
    const char *name;
    /* Items in the container before the timed operations */
    size_t items;
    /* Operations performed per sample, the loop inside CVXB_TIME must run exactly this many */
    size_t iters;
    size_t warmup;
    size_t samples;
    /* Samples finished so far, including warmup */
    size_t current;
    uint64_t start;
    uint64_t min;
    uint64_t max;
    double total;
};

void cvxb_do_nothing(void *ptr);
uint64_t cvxb_clock_now(void);

bool cvxb_next(struct cvxb_bench *b);
bool cvxb_start(struct cvxb_bench *b);
bool cvxb_stop(struct cvxb_bench *b);
void cvxb_run(void (*fn)(struct cvxb_bench *), const char *name, const size_t *items, size_t iters,
              size_t count);

/* Repeat the body for every warmup and timed sample. Setup that must not be timed goes here. */
#define CVXB_LOOP(b) while (cvxb_next(b))

/* Time the body as one sample. Must run exactly once per CVXB_LOOP iteration. */
#define CVXB_TIME(b) \
    for (bool cvxb_timing_ = cvxb_start(b); cvxb_timing_; cvxb_timing_ = cvxb_stop(b))

#define CVXB_UNPAREN(...) __VA_ARGS__

#define CVXB_EVAL(...) CVXB_EVAL4(CVXB_EVAL4(CVXB_EVAL4(CVXB_EVAL4(__VA_ARGS__))))
#define CVXB_EVAL4(...) __VA_ARGS__
#define CVXB_PARENS ()

#define CVXB_FOR_EACH(items, iters, count, ...) \
    __VA_OPT__(CVXB_EVAL(CVXB_FOR_EACH_HELPER(items, iters, count, __VA_ARGS__)))

#define CVXB_FOR_EACH_HELPER(items, iters, count, current, ...) \
    cvxb_run(current, #current, items, iters, count); \
    __VA_OPT__(CVXB_FOR_EACH_AGAIN CVXB_PARENS(items, iters, count, __VA_ARGS__))

#define CVXB_FOR_EACH_AGAIN() CVXB_FOR_EACH_HELPER

/**
 * Run every benchmark once per item count
 *
 * @param name Name for this test suite
 * @param iters Operations each benchmark performs per timed sample
 * @param items Parenthesized list: (0, 1000, 100000)
 * @param ... List of benchmark functions
 *
 */
#define CVXB_SUITE(name, iters, items, ...) \
    void name(void) \
    { \
        const size_t cvxb_items[] = { CVXB_UNPAREN items }; \
        const size_t cvxb_count = sizeof(cvxb_items) / sizeof(cvxb_items[0]); \
        printf("  %s:\n", #name); \
        CVXB_FOR_EACH(cvxb_items, iters, cvxb_count, __VA_ARGS__) \
    }

/**
 * Run every benchmark suite
 *
 * @param name Name for this test suite
 * @param ... List of benchmark suite functions
 *
 */
#define CVXB_MAIN(name, ...) \
    int main(void) \
    { \
        printf("\nBenchmarks for %s (ns/op)\n", #name); \
        void (*suites[])(void) = { __VA_ARGS__ }; \
        size_t count = sizeof(suites) / sizeof(suites[0]); \
        for (size_t i = 0; i < count; i++) \
            suites[i](); \
        return 0; \
    }

#endif /* CVXB_BENCH_H */
