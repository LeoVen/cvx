#ifndef CVXB_UTIL_H
#define CVXB_UTIL_H

#include <stddef.h>
#include <stdint.h>

void cvxb_print_progress(size_t current, size_t total, size_t bar_width, const char *text);
void cvxb_print_clear_progress(void);

size_t cvxu_hash_int32(const int32_t *item);
int cvxu_comp_int32(const int32_t *a, const int32_t *b);

size_t cvxu_random_bounded(size_t upper_bound);
void cvxu_shuffle_int(int32_t *arr, size_t n);

#endif /* CVXB_UTIL_H */
