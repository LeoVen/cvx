#include "cvx/flags.h"
#include "cvxb_bench.h"
#include "cvxb_funcs.h"
#include "hamt.h"
#include <stdlib.h>

static struct HAMTVtabK int32_vtabk = {
    .hash = hash_int32,
    .comp = compare_int32,
};

static void hamt_bench_init_filled(struct HAMT *hamt, const struct cvxb_keys *keys)
{
    if (hamt_init(hamt, &int32_vtabk, NULL) != CVX_FLAG_OK)
        abort();

    for (size_t i = 0; i < keys->items; i++)
    {
        if (hamt_insert(hamt, keys->fill[i], 0) != CVX_FLAG_OK)
            abort();
    }
}

static void hamt_bench_insert(struct cvxb_bench *b)
{
    struct cvxb_keys keys = cvxb_keys_absent(b->items, b->iters);

    enum cvx_flags flag;
    CVXB_LOOP (b)
    {
        struct HAMT hamt;
        hamt_bench_init_filled(&hamt, &keys);

        CVXB_TIME (b)
        {
            for (size_t i = 0; i < b->iters; i++)
                flag = hamt_insert(&hamt, keys.ops[i], 0);
        }

        hamt_drop(&hamt);
    }

    (void)flag;

    cvxb_keys_drop(&keys);
}

static void hamt_bench_get(struct cvxb_bench *b, struct cvxb_keys keys)
{
    struct HAMT hamt;
    hamt_bench_init_filled(&hamt, &keys);

    enum cvx_flags flag;
    int32_t out;
    CVXB_LOOP (b)
    {
        CVXB_TIME (b)
        {
            for (size_t i = 0; i < b->iters; i++)
            {
                flag = hamt_get(&hamt, keys.ops[i], &out);
                cvxb_do_nothing(&out);
            }
        }
    }

    (void)flag;
    hamt_drop(&hamt);
    cvxb_keys_drop(&keys);
}

static void hamt_bench_get_hit(struct cvxb_bench *b)
{
    hamt_bench_get(b, cvxb_keys_present(b->items, b->iters));
}

static void hamt_bench_get_miss(struct cvxb_bench *b)
{
    hamt_bench_get(b, cvxb_keys_absent(b->items, b->iters));
}

// clang-format off
CVXB_SUITE(cvx_hamt_bench_insert, 100'000, (0, 100000),
    hamt_bench_insert,
)
CVXB_SUITE(cvx_hamt_bench_get, 100'000, (1000, 400000, 800000, 1600000),
    hamt_bench_get_hit,
    hamt_bench_get_miss,
)

CVXB_MAIN(HAMT,
    cvx_hamt_bench_insert,
    cvx_hamt_bench_get,
)
// clang-format on
