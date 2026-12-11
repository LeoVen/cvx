#include "cvx/flags.h"
#include "cvxt_alloc.h"
#include "cvxt_funcs.h"
#include "cvxt_test.h"
#include "skipmap.h"
#include "skipset.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#define SEED 0xAAAAA

static bool prv_head_is_empty(struct SkipMapNode const *head)
{
    if (!head || head->height == 0 || head->prev)
        return false;
    for (size_t i = 0; i < head->height; i++)
        if (head->next[i])
            return false;
    return true;
}

static bool prv_set_head_is_empty(struct SkipSetNode const *head)
{
    if (!head || head->height == 0 || head->prev)
        return false;
    for (size_t i = 0; i < head->height; i++)
        if (head->next[i])
            return false;
    return true;
}

static void skiplist_init_validation(struct cvxt_test *t)
{
    struct SkipMapVtabK no_comp = { 0 };
    struct SkipMapVtabV vtabv = { 0 };
    struct SkipMap map;

    CVXTEST(t, skm_init(&map, NULL, &vtabv, SEED) == CVX_FLAG_VTAB);
    CVXTEST(t, map.head == NULL);
    CVXTEST(t, skm_init(&map, &no_comp, &vtabv, SEED) == CVX_FLAG_VTAB);
    CVXTEST(t, map.head == NULL);
}

static void skiplist_init_state(struct cvxt_test *t)
{
    struct SkipMapVtabK vtabk = { .comp = compare_void_as_int };
    struct SkipMapVtabV vtabv = { 0 };
    struct SkipMap map;

    CVXTEST(t, skm_init(&map, &vtabk, &vtabv, SEED) == CVX_FLAG_OK);
    CVXTEST(t, map.count == 0);
    CVXTEST(t, map.vtabk == &vtabk);
    CVXTEST(t, map.vtabv == &vtabv);
    CVXTEST(t, map.rng == SEED);
    CVXTEST(t, map.tail == NULL);
    CVXTEST(t, prv_head_is_empty(map.head));
    skm_drop(&map);

    CVXTEST(t, skm_init(&map, &vtabk, NULL, SEED) == CVX_FLAG_OK);
    CVXTEST(t, map.vtabv == NULL);
    CVXTEST(t, prv_head_is_empty(map.head));
    skm_drop(&map);
}

static void skiplist_init_alloc(struct cvxt_test *t)
{
    struct SkipMapVtabK vtabk = { .comp = compare_void_as_int };
    struct SkipMap map;

    CVXT_MALLOC_FAIL_NEXT();
    CVXTEST(t, skm_init(&map, &vtabk, NULL, SEED) == CVX_FLAG_ALLOC);
    CVXTEST(t, map.head == NULL);
    CVXT_MALLOC_RESET();
}

static void skiplist_set_init_validation(struct cvxt_test *t)
{
    struct SkipSetVtabK no_comp = { 0 };
    struct SkipSet set;

    CVXTEST(t, sks_init(&set, NULL, SEED) == CVX_FLAG_VTAB);
    CVXTEST(t, set.head == NULL);
    CVXTEST(t, sks_init(&set, &no_comp, SEED) == CVX_FLAG_VTAB);
    CVXTEST(t, set.head == NULL);
}

static void skiplist_set_init_state(struct cvxt_test *t)
{
    struct SkipSetVtabK vtabk = { .comp = compare_void_as_int };
    struct SkipSet set;

    CVXTEST(t, sks_init(&set, &vtabk, SEED) == CVX_FLAG_OK);
    CVXTEST(t, set.count == 0);
    CVXTEST(t, set.vtabk == &vtabk);
    CVXTEST(t, set.rng == SEED);
    CVXTEST(t, set.tail == NULL);
    CVXTEST(t, prv_set_head_is_empty(set.head));
    sks_drop(&set);
}

static void skiplist_set_init_alloc(struct cvxt_test *t)
{
    struct SkipSetVtabK vtabk = { .comp = compare_void_as_int };
    struct SkipSet set;

    CVXT_MALLOC_FAIL_NEXT();
    CVXTEST(t, sks_init(&set, &vtabk, SEED) == CVX_FLAG_ALLOC);
    CVXTEST(t, set.head == NULL);
    CVXT_MALLOC_RESET();
}

static void skiplist_drop_accepts_null(struct cvxt_test *t)
{
    struct SkipMap *map = NULL;
    skm_drop(map);
    struct SkipSet *set = NULL;
    sks_drop(set);
    CVXTEST(t, true == true);
}

// clang-format off
CVXT_SUITE(cvx_skiplist_tests_map_init,
    skiplist_init_validation,
    skiplist_init_state,
    skiplist_init_alloc,
)
CVXT_SUITE(cvx_skiplist_tests_set_init,
    skiplist_set_init_validation,
    skiplist_set_init_state,
    skiplist_set_init_alloc,
)
CVXT_SUITE(cvx_skiplist_tests_drop_accepts_null,
    skiplist_drop_accepts_null,
)

CVXT_MAIN(Skiplist,
    cvx_skiplist_tests_map_init,
    cvx_skiplist_tests_set_init,
)
// clang-format on
