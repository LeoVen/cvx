#include "cvxb_funcs.h"
#include "cvxb_random.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

size_t hash_int32(const int32_t *item)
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

int compare_int32(const int32_t *a, const int32_t *b)
{
    return (*a > *b) - (*a < *b);
}

static void *cvxb_malloc_or_abort(size_t size)
{
    void *ptr = malloc(size);
    if (!ptr && size > 0)
    {
        fprintf(stderr, "cvxb: out of memory\n");
        abort();
    }
    return ptr;
}

// Shuffled range [0, total) split into fill and ops
static struct cvxb_keys cvxb_keys_split(size_t items, size_t iters)
{
    size_t total = items + iters;
    int32_t *range = cvxb_malloc_or_abort(sizeof(int32_t) * total);
    for (size_t i = 0; i < total; i++)
        range[i] = (int32_t)i;

    cvxb_splitmix64_state = CVXB_SEED;
    cvxb_shuffle_int32(range, total);

    struct cvxb_keys keys = {
        .fill = cvxb_malloc_or_abort(sizeof(int32_t) * items),
        .items = items,
        .ops = cvxb_malloc_or_abort(sizeof(int32_t) * iters),
        .iters = iters,
    };
    memcpy(keys.fill, range, sizeof(int32_t) * items);
    memcpy(keys.ops, range + items, sizeof(int32_t) * iters);

    free(range);
    return keys;
}

struct cvxb_keys cvxb_keys_absent(size_t items, size_t iters)
{
    return cvxb_keys_split(items, iters);
}

struct cvxb_keys cvxb_keys_present(size_t items, size_t iters)
{
    if (items == 0)
    {
        fprintf(stderr, "cvxb_keys_present: needs at least one item to look up\n");
        abort();
    }

    struct cvxb_keys keys = cvxb_keys_split(items, 0);
    free(keys.ops);
    keys.ops = cvxb_malloc_or_abort(sizeof(int32_t) * iters);
    keys.iters = iters;

    // Look up in a different order than inserted
    int32_t *order = cvxb_malloc_or_abort(sizeof(int32_t) * items);
    memcpy(order, keys.fill, sizeof(int32_t) * items);
    cvxb_shuffle_int32(order, items);

    for (size_t i = 0; i < iters; i++)
        keys.ops[i] = order[i % items];

    free(order);
    return keys;
}

void cvxb_keys_drop(struct cvxb_keys *keys)
{
    free(keys->fill);
    free(keys->ops);
    *keys = (struct cvxb_keys){ 0 };
}
