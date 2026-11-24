#ifndef CVXB_FUNCS_H
#define CVXB_FUNCS_H

#include <stddef.h>
#include <stdint.h>

/* Seed used for every generated key set, so runs are reproducible. */
#ifndef CVXB_SEED
#define CVXB_SEED 0xAAAAAAA
#endif

size_t hash_int32(const int32_t *item);
int compare_int32(const int32_t *a, const int32_t *b);

struct cvxb_keys
{
    /* Keys to put in the container before timing */
    int32_t *fill;
    size_t items;
    /* Key for each timed operation */
    int32_t *ops;
    size_t iters;
};

/* ops are distinct keys that are not in fill, for inserts and missed lookups */
struct cvxb_keys cvxb_keys_absent(size_t items, size_t iters);
/* ops are keys from fill, repeating them when items < iters; items must be at least 1 */
struct cvxb_keys cvxb_keys_present(size_t items, size_t iters);
void cvxb_keys_drop(struct cvxb_keys *keys);

#endif /* CVXB_FUNCS_H */
