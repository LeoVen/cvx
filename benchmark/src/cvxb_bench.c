#include "cvxb_bench.h"
#include "cvxb_util.h"
#include <stdbool.h>
#include <stdint.h>
#include <time.h>

struct cvxb_result cvxb_loop(struct cvxb_bench *bench, size_t samples, const char *stage);

const size_t W = 20;

void cvxb_do_nothing(void *ptr)
{
    __asm__ volatile("" : : "r"(ptr), "m"(ptr) : "memory");
}

struct cvxb_result cvxb_loop(struct cvxb_bench *bench, size_t samples, const char *stage)
{
    struct cvxb_result result = { 0 };
    uint64_t min = UINT64_MAX, max = 0;
    double total = 0;
    bool setup_in_loop = true;
    void *state;

    if (bench->one_time_setup)
    {
        state = bench->setup(bench->items, bench->iters);
        setup_in_loop = false;
    }

    for (size_t i = 0; i < samples; i++)
    {
        if (setup_in_loop)
            state = bench->setup(bench->items, bench->iters);

        uint64_t nanos1 = cvxb_clock_now();
        bench->run(state, bench->iters);
        uint64_t nanos2 = cvxb_clock_now();

        uint64_t diff = nanos2 - nanos1;
        total += diff;
        if (diff < min)
            min = diff;
        if (diff > max)
            max = diff;

        if (setup_in_loop)
            bench->teardown(state);

        cvxb_print_progress(i + 1, samples, W, stage);
    }

    if (bench->one_time_setup)
        bench->teardown(state);

    cvxb_print_clear_progress();

    result.name = bench->name;
    result.avg = (total / (double)samples) / (double)bench->iters;
    result.min = (double)min / (double)bench->iters;
    result.max = (double)max / (double)bench->iters;

    return result;
}

struct cvxb_result cvxb_bench(struct cvxb_bench *bench)
{
    /// TODO: have a -D define or a confidence-based sampling
    size_t samples = 1000;

    printf("[ BENCH %s]\n", bench->name);

    cvxb_loop(bench, bench->warmup, "WARMUP");
    struct cvxb_result result = cvxb_loop(bench, samples, "SAMPLING");

    cvxb_print_result(&result);

    return result;
}

void cvxb_print_result(struct cvxb_result *result)
{
    printf("  | avg: %f\n", result->avg);
    printf("  | min: %f\n", result->min);
    printf("  | max: %f\n", result->max);
}

uint64_t cvxb_clock_now(void)
{
    struct timespec tp;
    clock_gettime(CLOCK_MONOTONIC, &tp);
    return (uint64_t)tp.tv_sec * (uint64_t)1000000000 + (uint64_t)tp.tv_nsec;
}
