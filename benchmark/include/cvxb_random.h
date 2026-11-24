#ifndef CVXB_RANDOM_H
#define CVXB_RANDOM_H

#include <stddef.h>
#include <stdint.h>

extern uint64_t cvxb_splitmix64_state;
uint64_t cvxb_splitmix64(void);

size_t cvxb_random_bounded(size_t upper_bound);
void cvxb_shuffle_int32(int32_t *arr, size_t n);

#endif /* CVXB_RANDOM_H */
