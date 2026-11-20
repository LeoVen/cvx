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
