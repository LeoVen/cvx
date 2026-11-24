#include "cvxb_random.h"

uint64_t cvxb_splitmix64_state; // Seeded with any 64-bit integer

uint64_t cvxb_splitmix64(void)
{
    cvxb_splitmix64_state += 0x9e3779b97f4a7c15ULL;
    uint64_t z = cvxb_splitmix64_state;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

// Unbiased random index in [0, upper_bound) using Lemire's method
size_t cvxb_random_bounded(size_t upper_bound)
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

void cvxb_shuffle_int32(int32_t *arr, size_t n)
{
    if (n <= 1)
        return;

    for (size_t i = n - 1; i > 0; i--)
    {
        size_t j = cvxb_random_bounded(i + 1); // Uniformly picks 0 <= j <= i
        int32_t tmp = arr[i];
        arr[i] = arr[j];
        arr[j] = tmp;
    }
}
