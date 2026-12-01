#include "cvxb_bench.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

static const size_t W = 20;

static void cvxb_print_progress(size_t current, size_t total, size_t bar_width, const char *text)
{
    if (total == 0)
        return;
    if (current > total)
        current = total;

    double ratio = (double)current / (double)total;
    size_t filled = (size_t)(ratio * (double)bar_width);

    printf("\r[");
    for (size_t i = 0; i < bar_width; i++)
    {
        if (i < filled)
        {
            putchar('=');
        }
        else if (i == filled && current < total)
        {
            putchar('>');
        }
        else
        {
            putchar(' ');
        }
    }
    printf("] %3d%% (%zu/%zu) %s", (int)(ratio * 100.0), current, total, text);
    fflush(stdout);
}

static void cvxb_print_clear_progress(void)
{
    printf("\r%*s\r", 80, "");
    fflush(stdout);
}

void cvxb_do_nothing(void *ptr)
{
    __asm__ volatile("" : : "r"(ptr), "m"(ptr) : "memory");
}

uint64_t cvxb_clock_now(void)
{
    struct timespec tp;
    clock_gettime(CLOCK_MONOTONIC, &tp);
    return (uint64_t)tp.tv_sec * (uint64_t)1000000000 + (uint64_t)tp.tv_nsec;
}

bool cvxb_next(struct cvxb_bench *b)
{
    if (b->current < b->warmup)
        cvxb_print_progress(b->current, b->warmup, W, "WARMUP");
    else
        cvxb_print_progress(b->current - b->warmup, b->samples, W, "SAMPLING");

    return b->current < b->warmup + b->samples;
}

bool cvxb_start(struct cvxb_bench *b)
{
    b->start = cvxb_clock_now();
    return true;
}

bool cvxb_stop(struct cvxb_bench *b)
{
    uint64_t diff = cvxb_clock_now() - b->start;

    if (b->current >= b->warmup)
    {
        b->total += diff;
        if (diff < b->min)
            b->min = diff;
        if (diff > b->max)
            b->max = diff;
    }

    b->current++;
    return false;
}

void cvxb_run(void (*fn)(struct cvxb_bench *), const char *name, const size_t *items, size_t iters,
              size_t count)
{
    for (size_t i = 0; i < count; i++)
    {
        struct cvxb_bench b = {
            .name = name,
            .items = items[i],
            .iters = iters,
            .warmup = CVXB_WARMUP,
            .samples = CVXB_SAMPLES,
            .min = UINT64_MAX,
        };

        fn(&b);
        cvxb_print_clear_progress();

        double iters = (double)b.iters;
        printf("    %-32s items %-9zu avg %8.2f  min %8.2f  max %8.2f\n", b.name, b.items,
               b.total / (double)b.samples / iters, (double)b.min / iters, (double)b.max / iters);
    }
}
