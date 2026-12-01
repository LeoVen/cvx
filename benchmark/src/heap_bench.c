#include "cvx/flags.h"
#include "cvxb_bench.h"
#include "cvxb_funcs.h"
#include "heapint.h"
#include <stdlib.h>

static struct HeapIntVtabV int32_vtabv = {
    .comp = compare_int32,
};

static void heap_bench_init_filled(struct HeapInt *heap, const struct cvxb_keys *keys)
{
    if (hi_init(heap, &int32_vtabv, keys->items) != CVX_FLAG_OK)
        abort();

    for (size_t i = 0; i < keys->items; i++)
    {
        if (hi_push(heap, keys->fill[i]) != CVX_FLAG_OK)
            abort();
    }
}

static void heap_bench_insert(struct cvxb_bench *b)
{
    struct cvxb_keys keys = cvxb_keys_absent(b->items, b->iters);

    enum cvx_flags flag;
    CVXB_LOOP (b)
    {
        struct HeapInt heap;
        heap_bench_init_filled(&heap, &keys);

        CVXB_TIME (b)
        {
            for (size_t i = 0; i < b->iters; i++)
                flag = hi_push(&heap, keys.ops[i]);
        }

        hi_drop(&heap);
    }

    (void)flag;

    cvxb_keys_drop(&keys);
}

static void heap_bench_pop(struct cvxb_bench *b)
{
    struct cvxb_keys keys = cvxb_keys_present(b->items, b->iters);
    struct HeapInt heap;
    heap_bench_init_filled(&heap, &keys);

    int32_t *popped = malloc(sizeof(int32_t) * b->iters);
    if (!popped)
        abort();

    enum cvx_flags flag;
    CVXB_LOOP (b)
    {
        CVXB_TIME (b)
        {
            for (size_t i = 0; i < b->iters; i++)
                flag = hi_pop(&heap, &popped[i]);
        }

        for (size_t i = 0; i < b->iters; i++)
            flag = hi_push(&heap, popped[i]);
    }

    (void)flag;
    free(popped);
    hi_drop(&heap);
    cvxb_keys_drop(&keys);
}

// clang-format off
CVXB_SUITE(cvx_heap_bench_push, 100'000, (0, 100'000, 200'000, 400'000),
    heap_bench_insert,
)
CVXB_SUITE(cvx_heap_bench_pop, 100'000, (100'000, 200'000, 400'000, 800'000, 1'600'000, 3'200'000),
    heap_bench_pop,
)

CVXB_MAIN(HEAP,
    cvx_heap_bench_push,
    cvx_heap_bench_pop,
)
// clang-format on
