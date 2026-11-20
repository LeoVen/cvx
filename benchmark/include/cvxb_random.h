#ifndef CVXB_RANDOM_H
#define CVXB_RANDOM_H

#include <stdint.h>

extern uint64_t cvxb_splitmix64_state;
uint64_t cvxb_splitmix64(void);

#endif /* CVXB_RANDOM_H */
