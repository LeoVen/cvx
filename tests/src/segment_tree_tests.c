#include "cvx/flags.h"
#include "cvxt_alloc.h"
#include "cvxt_funcs.h"
#include "cvxt_test.h"
#include "segment_tree.h"
#include <stdbool.h>
#include <stdint.h>

// Checks every node of the tree against values: leaves, padding and inner sums.
static void prv_st_check_sums(struct cvxt_test *t, struct SegmentTree *st, intptr_t const *values,
                              size_t count)
{
    CVXTEST(t, st->count == count);

    for (size_t i = 0; i < count; i++)
        CVXTEST(t, st->tree[st->leaves + i] == cvxt_void(values[i]));
    for (size_t i = st->leaves + count; i < 2 * st->leaves; i++)
        CVXTEST(t, st->tree[i] == st->identity);
    for (size_t node = 1; node < st->leaves; node++)
        CVXTEST(t, st->tree[node] ==
                       combine_void_as_int_sum(&st->tree[2 * node], &st->tree[2 * node + 1]));

    for (size_t from = 0; from <= count; from++)
    {
        intptr_t expected = 0;
        for (size_t to = from; to <= count; to++)
        {
            void *out;
            CVXTEST(t, st_query(st, from, to, &out) == CVX_FLAG_OK);
            CVXTEST(t, cvxt_int(out) == expected);
            if (to < count)
                expected += values[to];
        }
    }
}

static void segment_tree_init_validation(struct cvxt_test *t)
{
    struct SegmentTree st;
    CVXTEST(t, st_init(&st, NULL, cvxt_void(0), 4) == CVX_FLAG_VTAB);
    CVXTEST(t, st.tree == NULL);
    CVXTEST(t, st_build(&st, NULL, cvxt_void(0), NULL, 0) == CVX_FLAG_VTAB);
    CVXTEST(t, st.tree == NULL);
}

static void segment_tree_init_state(struct cvxt_test *t)
{
    struct SegmentTree st;
    intptr_t values[5] = { 0 };

    CVXTEST(t, st_init(&st, combine_void_as_int_sum, cvxt_void(0), 5) == CVX_FLAG_OK);
    CVXTEST(t, st.leaves == 8);
    CVXTEST(t, st.identity == cvxt_void(0));
    prv_st_check_sums(t, &st, values, 5);
    st_drop(&st);

    CVXTEST(t, st_init(&st, combine_void_as_int_sum, cvxt_void(0), 0) == CVX_FLAG_OK);
    CVXTEST(t, st.leaves == 1);
    prv_st_check_sums(t, &st, values, 0);
    st_drop(&st);
}

static void segment_tree_build(struct cvxt_test *t)
{
    struct SegmentTree st;
    intptr_t values[] = { 3, 1, 4, 1, 5, 9, 2, 6, 5, 3, 5 };
    void *items[sizeof(values) / sizeof(values[0])];
    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); i++)
        items[i] = cvxt_void(values[i]);

    // padding leaves
    for (size_t count = 1; count <= sizeof(values) / sizeof(values[0]); count++)
    {
        CVXTEST(t,
                st_build(&st, combine_void_as_int_sum, cvxt_void(0), items, count) == CVX_FLAG_OK);
        prv_st_check_sums(t, &st, values, count);
        st_drop(&st);
    }

    // empty
    CVXTEST(t, st_build(&st, combine_void_as_int_sum, cvxt_void(0), NULL, 0) == CVX_FLAG_OK);
    CVXTEST(t, st.leaves == 1);
    prv_st_check_sums(t, &st, values, 0);
    st_drop(&st);
}

static void segment_tree_build_alloc(struct cvxt_test *t)
{
    struct SegmentTree st;
    void *items[] = { cvxt_void(1), cvxt_void(2), cvxt_void(3) };

    CVXT_MALLOC_FAIL_NEXT();
    CVXTEST(t, st_build(&st, combine_void_as_int_sum, cvxt_void(0), items, 3) == CVX_FLAG_ALLOC);
    CVXT_MALLOC_RESET();
    CVXTEST(t, st.tree == NULL);
    CVXTEST(t, st.count == 0);
    st_drop(&st);
}

static void segment_tree_clone(struct cvxt_test *t)
{
    struct SegmentTree st, clone;
    intptr_t values[] = { 3, 1, 4, 1, 5 };
    void *items[] = { cvxt_void(3), cvxt_void(1), cvxt_void(4), cvxt_void(1), cvxt_void(5) };

    CVXTEST(t, st_build(&st, combine_void_as_int_sum, cvxt_void(0), items, 5) == CVX_FLAG_OK);

    CVXT_MALLOC_RESET();
    CVXTEST(t, st_clone(&st, &clone) == CVX_FLAG_OK);
    CVXTEST(t, CVXT_MALLOC_COUNT() == 1);
    CVXTEST(t, clone.tree != st.tree);
    CVXTEST(t, clone.leaves == st.leaves);
    CVXTEST(t, clone.combine == st.combine);
    CVXTEST(t, clone.identity == st.identity);
    prv_st_check_sums(t, &clone, values, 5);

    // independent from the original
    CVXTEST(t, st_set(&clone, 0, cvxt_void(10)) == CVX_FLAG_OK);
    prv_st_check_sums(t, &st, values, 5);
    values[0] = 10;
    prv_st_check_sums(t, &clone, values, 5);

    st_drop(&st);
    st_drop(&clone);

    // empty
    CVXTEST(t, st_init(&st, combine_void_as_int_sum, cvxt_void(0), 0) == CVX_FLAG_OK);
    CVXTEST(t, st_clone(&st, &clone) == CVX_FLAG_OK);
    CVXTEST(t, clone.leaves == 1);
    prv_st_check_sums(t, &clone, values, 0);
    st_drop(&st);
    st_drop(&clone);
}

static void segment_tree_clone_alloc(struct cvxt_test *t)
{
    struct SegmentTree st, clone;

    CVXTEST(t, st_init(&st, combine_void_as_int_sum, cvxt_void(0), 5) == CVX_FLAG_OK);

    CVXT_MALLOC_FAIL_NEXT();
    CVXTEST(t, st_clone(&st, &clone) == CVX_FLAG_ALLOC);
    CVXT_MALLOC_RESET();
    CVXTEST(t, clone.tree == NULL);
    CVXTEST(t, clone.count == 0);
    CVXTEST(t, clone.leaves == 0);

    st_drop(&st);
    st_drop(&clone);
}

// clang-format off
CVXT_SUITE(cvx_segment_tree_tests_init,
    segment_tree_init_validation,
    segment_tree_init_state,
)
CVXT_SUITE(cvx_segment_tree_tests_build,
    segment_tree_build,
    segment_tree_build_alloc,
)
CVXT_SUITE(cvx_segment_tree_tests_clone,
    segment_tree_clone,
    segment_tree_clone_alloc,
)

CVXT_MAIN(SegmentTree,
    cvx_segment_tree_tests_init,
    cvx_segment_tree_tests_build,
    cvx_segment_tree_tests_clone,
)
// clang-format on
