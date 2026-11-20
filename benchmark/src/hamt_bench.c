#include "cvx/flags.h"
#include "cvxb_bench.h"
#include "cvxb_random.h"
#include "cvxb_util.h"
#include "hamt.h"
#include <stdlib.h>

struct cvxb_state
{
    struct HAMT hamt;
    int32_t *keys_new;
    int32_t *keys_added;
};

static struct HAMTVtabK vtabk = {
    .hash = cvxu_hash_int32,
    .comp = cvxu_comp_int32,
};

void *cvx_hamt_setup(size_t items, size_t iters)
{
    enum cvx_flags flag;
    struct cvxb_state *state = malloc(sizeof(struct cvxb_state));
    state->keys_added = malloc(sizeof(int32_t) * items);
    state->keys_new = malloc(sizeof(int32_t) * iters);

    size_t c = 0;
    size_t total_candidates = items + iters;
    int32_t *candidates = malloc(sizeof(int32_t) * total_candidates);
    for (size_t i = 0; i < total_candidates; i++)
        candidates[i] = i;

    // TODO: maybe seed could come from a -D define
    cvxb_splitmix64_state = 0xAAAAAAA;
    cvxu_shuffle_int(candidates, total_candidates);

    flag = hamt_init(&state->hamt, &vtabk, NULL);
    if (flag != CVX_FLAG_OK)
        abort();

    // pre-fill
    for (size_t i = 0; i < items; i++, c++)
    {
        flag = hamt_insert(&state->hamt, candidates[c], 0);
        if (flag != CVX_FLAG_OK)
            abort();
        state->keys_added[i] = candidates[c];
    }

    // generate keys
    for (size_t i = 0; i < iters; i++, c++)
    {
        state->keys_new[i] = candidates[c];
    }

    free(candidates);
    return state;
}

void cvx_hamt_teardown(void *s)
{
    struct cvxb_state *state = s;
    hamt_drop(&state->hamt);
    free(state->keys_new);
    free(state->keys_added);
    free(state);
}

void cvx_hamt_run_insert(void *state, size_t iters)
{
    enum cvx_flags flag;
    struct cvxb_state *s = state;

    for (size_t i = 0; i < iters; i++)
        flag = hamt_insert(&s->hamt, s->keys_new[i], 0);

    (void)flag;
}

void cvx_hamt_run_get(void *state, size_t iters)
{
    enum cvx_flags flag;
    struct cvxb_state *s = state;

    int32_t out;
    for (size_t i = 0; i < iters; i++)
    {
        flag = hamt_get(&s->hamt, s->keys_added[i], &out);
        cvxb_do_nothing(&out);
    }

    (void)flag;
}

struct cvxb_bench HAMT_BENCH_INSERT_FROM_EMPTY = {
    .name = "HAMT: insert from 0 to N",
    .setup = cvx_hamt_setup,
    .teardown = cvx_hamt_teardown,
    .run = cvx_hamt_run_insert,
    .items = 0,
    .iters = 100000,
    .warmup = 200,
    .one_time_setup = false,
};

struct cvxb_bench HAMT_BENCH_INSERT_FROM_NON_EMPTY = {
    .name = "HAMT: insert from N to M",
    .setup = cvx_hamt_setup,
    .teardown = cvx_hamt_teardown,
    .run = cvx_hamt_run_insert,
    .items = 100000,
    .iters = 100000,
    .warmup = 200,
    .one_time_setup = false,
};

struct cvxb_bench HAMT_BENCH_GET_400K = {
    .name = "HAMT: get 400k",
    .setup = cvx_hamt_setup,
    .teardown = cvx_hamt_teardown,
    .run = cvx_hamt_run_get,
    .items = 400000,
    .iters = 100000,
    .warmup = 200,
    .one_time_setup = true,
};

struct cvxb_bench HAMT_BENCH_GET_800K = {
    .name = "HAMT: get 800k",
    .setup = cvx_hamt_setup,
    .teardown = cvx_hamt_teardown,
    .run = cvx_hamt_run_get,
    .items = 800000,
    .iters = 100000,
    .warmup = 200,
    .one_time_setup = true,
};

struct cvxb_bench HAMT_BENCH_GET_1600K = {
    .name = "HAMT: get 1600k",
    .setup = cvx_hamt_setup,
    .teardown = cvx_hamt_teardown,
    .run = cvx_hamt_run_get,
    .items = 1600000,
    .iters = 100000,
    .warmup = 200,
    .one_time_setup = true,
};

int main(void)
{
    // cvxb_bench(&HAMT_BENCH_INSERT_FROM_EMPTY);
    // cvxb_bench(&HAMT_BENCH_INSERT_FROM_NON_EMPTY);
    cvxb_bench(&HAMT_BENCH_GET_400K);
    cvxb_bench(&HAMT_BENCH_GET_800K);
    cvxb_bench(&HAMT_BENCH_GET_1600K);
    return 0;
}
