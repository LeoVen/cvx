#ifndef CVXB_BENCH_H
#define CVXB_BENCH_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct cvxb_bench;
struct cvxb_result;

struct cvxb_bench
{
    const char *name;
    /// How many operations should run per sample
    size_t iters;
    /// Initial items to be added to the container before running
    size_t items;
    /// How many iterations before the real count starts
    size_t warmup;
    /// If *run does not modify the state, setup and teardown is ran only once
    bool one_time_setup;
    void *(*setup)(size_t items, size_t iters);
    void (*run)(void *state, size_t iters);
    void (*teardown)(void *state);
};

struct cvxb_result
{
    const char *name;
    double avg;
    double min;
    double max;
};

void cvxb_do_nothing(void *ptr);
struct cvxb_result cvxb_bench(struct cvxb_bench *bench);
void cvxb_print_result(struct cvxb_result *result);
uint64_t cvxb_clock_now(void);

#endif /* CVXB_BENCH_H */
