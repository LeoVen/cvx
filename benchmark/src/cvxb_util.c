#include "cvxb_util.h"
#include "cvxb_random.h"
#include <stdio.h>
#include <stdlib.h>

void cvxb_print_progress(size_t current, size_t total, size_t bar_width, const char *text)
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

void cvxb_print_clear_progress(void)
{
    printf("\r%*s\r", 80, "");
    fflush(stdout);
}

size_t cvxu_hash_int32(const int32_t *item)
{
    uint32_t key = *item;
    key = (key + 0x7ed55d16) + (key << 12);
    key = (key ^ 0xc761c23c) ^ (key >> 19);
    key = (key + 0x165667b1) + (key << 5);
    key = (key + 0xd3a2646c) ^ (key << 9);
    key = (key + 0xfd7046c5) + (key << 3);
    key = (key ^ 0xb55a4f09) ^ (key >> 16);
    return key;
}

int cvxu_comp_int32(const int32_t *a, const int32_t *b)
{
    return (*a > *b) - (*a < *b);
}

// Unbiased random index in [0, upper_bound) using Lemire's method
size_t cvxu_random_bounded(size_t upper_bound)
{
    uint64_t x = cvxb_splitmix64() >> 32;
    uint64_t m = x * upper_bound;
    uint64_t l = (uint32_t)m;
    if (l < upper_bound)
    {
        uint64_t t = -upper_bound % upper_bound;
        while (l < t)
        {
            x = cvxb_splitmix64() >> 32;
            m = x * upper_bound;
            l = (uint32_t)m;
        }
    }
    return m >> 32;
}

void cvxu_shuffle_int(int32_t *arr, size_t n)
{
    if (n <= 1)
        return;

    for (size_t i = n - 1; i > 0; i--)
    {
        size_t j = cvxu_random_bounded(i + 1); // Uniformly picks 0 <= j <= i
        int tmp = arr[i];
        arr[i] = arr[j];
        arr[j] = tmp;
    }
}
