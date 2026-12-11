#include "cvx/core.h"
#include "cvx/flags.h"
#include "cvxt_alloc.h"
#include "cvxt_funcs.h"
#include "cvxt_test.h"
#include "hamt.h"
#include <stdbool.h>
#include <stdint.h>

static struct HAMTVtabK int_vtabk = {
    .comp = compare_void_as_int,
    .copy = NULL,
    .drop = NULL,
    .hash = hash_void_as_int,
};

static void hamt_test_init_validation(struct cvxt_test *t)
{
    struct HAMT hamt;
    CVXTEST(t, hamt_init(&hamt, NULL, NULL) == CVX_FLAG_VTAB);
    CVXTEST(t, hamt_init(&hamt, &(struct HAMTVtabK){ 0 }, NULL) == CVX_FLAG_VTAB);
    CVXTEST(t, hamt_init(&hamt, &(struct HAMTVtabK){ .hash = hash_void_as_int }, NULL) ==
                   CVX_FLAG_VTAB);
    CVXTEST(t, hamt_init(&hamt, &(struct HAMTVtabK){ .comp = compare_void_as_int }, NULL) ==
                   CVX_FLAG_VTAB);
}

static void hamt_test_init_state(struct cvxt_test *t)
{
    struct HAMT hamt;
    CVXTEST(t, hamt_init(&hamt, &int_vtabk, NULL) == CVX_FLAG_OK);

    CVXTEST(t, hamt.vtabk == &int_vtabk);
    CVXTEST(t, hamt.count == 0);
    CVXTEST(t, hamt.root == NULL);
    CVXTEST(t, hamt.vtabv == NULL);

    hamt_drop(&hamt);
}

static void hamt_test_drop(struct cvxt_test *t)
{
    struct HAMT *hamt = NULL;
    hamt_drop(hamt);
    CVXTEST(t, true == true);
}

static void hamt_test_clone(struct cvxt_test *t)
{
    CVXTEST(t, 1 == true);
}

static void hamt_test_insert_validation(struct cvxt_test *t)
{
    struct HAMTVtabK vtabk = {
        .comp = compare_void_as_int,
        .hash = hash_void_collide_always,
    };
    struct HAMT hamt;
    CVXTEST(t, hamt_init(&hamt, &vtabk, NULL) == CVX_FLAG_OK);

    vtabk.comp = NULL;
    CVXTEST(t, hamt_insert(&hamt, NULL, NULL) == CVX_FLAG_VTAB);

    vtabk.comp = compare_void_as_int;
    vtabk.hash = NULL;
    CVXTEST(t, hamt_insert(&hamt, NULL, NULL) == CVX_FLAG_VTAB);

    hamt.vtabk = NULL;
    CVXTEST(t, hamt_insert(&hamt, NULL, NULL) == CVX_FLAG_VTAB);
}

static void hamt_test_insert_single(struct cvxt_test *t)
{
    struct HAMTVtabK vtabk = {
        .comp = compare_void_as_int,
        .hash = hash_void_collide_always,
    };
    struct HAMT hamt;
    CVXTEST(t, hamt_init(&hamt, &vtabk, NULL) == CVX_FLAG_OK);

    CVXTEST(t, hamt_insert(&hamt, cvxt_void(10), cvxt_void(12)) == CVX_FLAG_OK);
    CVXTEST(t, hamt.root != NULL);
    CVXTEST(t, hamt.root->type == CVX_HAMT_NODE_LEAF);
    CVXTEST(t, hamt.root->as.leaf.key == cvxt_void(10));
    CVXTEST(t, hamt.root->as.leaf.val == cvxt_void(12));
    CVXTEST(t, hamt.root->as.leaf.next == NULL);
    CVXTEST(t, hamt.count == 1);

    hamt_drop(&hamt);
}

static void hamt_test_insert_collide_single(struct cvxt_test *t)
{
    struct HAMTVtabK vtabk = {
        .comp = compare_void_as_int,
        .hash = hash_void_collide_always,
    };
    struct HAMT hamt;
    CVXTEST(t, hamt_init(&hamt, &vtabk, NULL) == CVX_FLAG_OK);

    CVXTEST(t, hamt_insert(&hamt, cvxt_void(10), cvxt_void(20)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(30), cvxt_void(40)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(50), cvxt_void(60)) == CVX_FLAG_OK);
    CVXTEST(t, hamt.root->as.leaf.next != NULL);
    CVXTEST(t, hamt.root->as.leaf.key == cvxt_void(10));
    CVXTEST(t, hamt.root->as.leaf.next->key == cvxt_void(30));
    CVXTEST(t, hamt.count == 3);

    hamt_drop(&hamt);
}

static void hamt_test_insert_duplicate(struct cvxt_test *t)
{
    struct HAMTVtabK vtabk = {
        .comp = compare_void_as_int,
        .hash = hash_void_collide_always,
    };
    struct HAMT hamt;
    CVXTEST(t, hamt_init(&hamt, &vtabk, NULL) == CVX_FLAG_OK);

    // First entry
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(10), cvxt_void(20)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(10), cvxt_void(20)) == CVX_FLAG_DUPLICATE);

    // Second ->next entry
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(20), cvxt_void(30)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(20), cvxt_void(30)) == CVX_FLAG_DUPLICATE);

    hamt_drop(&hamt);
}

static void hamt_test_insert_root_split(struct cvxt_test *t)
{
    struct HAMT hamt;
    CVXTEST(t, hamt_init(&hamt, &int_vtabk, NULL) == CVX_FLAG_OK);

    CVXTEST(t, hamt_insert(&hamt, cvxt_void(11), cvxt_void(12)) == CVX_FLAG_OK);

    // Split
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(12), cvxt_void(12)) == CVX_FLAG_OK);
    CVXTEST(t, hamt.root->type == CVX_HAMT_NODE_INTERNAL);
    CVXTEST(t, hamt.count == 2);

    hamt_drop(&hamt);
}

static void hamt_test_insert_make_subtree(struct cvxt_test *t)
{
    struct HAMTNode *node;
    struct HAMTVtabK vtabk = {
        .comp = compare_void_as_int,
        .hash = hash_void_as_int_ret_number,
    };
    struct HAMT hamt;
    CVXTEST(t, hamt_init(&hamt, &vtabk, NULL) == CVX_FLAG_OK);

    // clang-format off
    int values[] = {
        0b1000'01000'01000'11010,

        0b1000'01000'01010'11010,
        0b1000'01001'01010'11010,
        0b1000'01011'01010'11010,

        0b1001'01000'01010'11010,
        0b1011'01000'01010'11010,

        0b1000'01001'01010'10110,
        0b1000'01011'01010'10110,
    };
    // clang-format on

    // Cause a __make_subtree by having different hashes, but same depth 0 bits
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(values[0]), cvxt_void(1)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(values[1]), cvxt_void(2)) == CVX_FLAG_OK);
    CVXTEST(t, hamt.root->type == CVX_HAMT_NODE_INTERNAL);
    CVXTEST(t, cvx_popcount(hamt.root->as.internal.bitmap) == 1);

    // Insert more into that subtree
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(values[2]), cvxt_void(3)) == CVX_FLAG_OK);
    CVXTEST(t, cvx_popcount(hamt.root->as.internal.bitmap) == 1);
    CVXTEST(t, cvx_popcount(hamt.root->as.internal.children[0]->as.internal.bitmap) == 2);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(values[3]), cvxt_void(4)) == CVX_FLAG_OK);
    CVXTEST(t, cvx_popcount(hamt.root->as.internal.bitmap) == 1);
    CVXTEST(t, cvx_popcount(hamt.root->as.internal.children[0]->as.internal.bitmap) == 2);
    // values[0] is leaf, but values[1..3] are all in the same subtree because at depth 1 they match
    node = hamt.root->as.internal.children[0];
    CVXTEST(t, node->as.internal.children[0]->type == CVX_HAMT_NODE_LEAF);
    CVXTEST(t, node->as.internal.children[0]->as.leaf.val == cvxt_void(1));
    CVXTEST(t, node->as.internal.children[1]->type == CVX_HAMT_NODE_INTERNAL);
    CVXTEST(t, cvx_popcount(node->as.internal.children[1]->as.internal.bitmap) == 3);

    // Different subtree at depth 1 -> create another at depth 2
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(values[4]), cvxt_void(5)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(values[5]), cvxt_void(6)) == CVX_FLAG_OK);
    node = hamt.root->as.internal.children[0]->as.internal.children[1];
    // because values[1] bits at depth 2 is 0b1000, it lands on children[0]
    // values[2,3] bits are greater than 0b1000
    CVXTEST(t, node->as.internal.children[0]->type == CVX_HAMT_NODE_INTERNAL);
    CVXTEST(t, node->as.internal.children[1]->type == CVX_HAMT_NODE_LEAF);
    CVXTEST(t, node->as.internal.children[2]->type == CVX_HAMT_NODE_LEAF);
    // values[4,5] collide at depth 2 with values[1], so its made into a subtree
    node = node->as.internal.children[0];
    CVXTEST(t, cvx_popcount(node->as.internal.bitmap) == 3);
    // values[1,4,5] bits at depth 3 respectively: 0b1000, 0b1001, 0b1011, so this is the order
    CVXTEST(t, node->as.internal.children[0]->as.leaf.val == cvxt_void(2));
    CVXTEST(t, node->as.internal.children[1]->as.leaf.val == cvxt_void(5));
    CVXTEST(t, node->as.internal.children[2]->as.leaf.val == cvxt_void(6));

    // Different subtree at root
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(values[6]), cvxt_void(7)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(values[7]), cvxt_void(8)) == CVX_FLAG_OK);
    CVXTEST(t, cvx_popcount(hamt.root->as.internal.bitmap) == 2);

    hamt_drop(&hamt);
}

static void hamt_test_insert_max_depth(struct cvxt_test *t)
{
    struct HAMTVtabK vtabk = {
        .comp = compare_void_as_int,
        .hash = hash_void_as_int_ret_number,
    };
    struct HAMT hamt;
    CVXTEST(t, hamt_init(&hamt, &vtabk, NULL) == CVX_FLAG_OK);

    uint32_t values[] = {
        0b01'11111'11111'11111'11111'11111'11111,
        0b11'11111'11111'11111'11111'11111'11111,
    };

    CVXTEST(t, hamt_insert(&hamt, cvxt_void(values[0]), cvxt_void(1234)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(values[1]), cvxt_void(1234)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(values[0]), cvxt_void(1234)) == CVX_FLAG_DUPLICATE);

    hamt_drop(&hamt);
}

static void hamt_test_no_comp_on_different_hash(struct cvxt_test *t)
{
    struct HAMTVtabK vtabk = {
        .comp = compare_void_as_int_counter,
        .hash = hash_void_as_int_ret_number,
    };
    struct HAMT hamt;
    CVXTEST(t, hamt_init(&hamt, &vtabk, NULL) == CVX_FLAG_OK);

    uint32_t values[] = {
        0b01'11111'11111'11111'11111'11111'11111,
        0b11'11111'11111'11111'11111'11111'11111,
    };

    CVXTEST(t, hamt_insert(&hamt, cvxt_void(values[0]), cvxt_void(1234)) == CVX_FLAG_OK);

    cvxt_counter_vtab_comp = 0;

    // insert
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(values[0]), cvxt_void(1234)) == CVX_FLAG_DUPLICATE);
    CVXTEST(t, cvxt_counter_vtab_comp > 0);
    cvxt_counter_vtab_comp = 0;
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(values[1]), cvxt_void(1234)) == CVX_FLAG_OK);
    CVXTEST(t, cvxt_counter_vtab_comp == 0);

    // remove
    CVXTEST(t, hamt_remove(&hamt, cvxt_void(values[1]), NULL) == CVX_FLAG_OK);
    CVXTEST(t, cvxt_counter_vtab_comp > 0);
    cvxt_counter_vtab_comp = 0;
    CVXTEST(t, hamt_remove(&hamt, cvxt_void(values[1]), NULL) == CVX_FLAG_NOT_FOUND);
    CVXTEST(t, cvxt_counter_vtab_comp == 0);

    // get
    CVXTEST(t, hamt_get(&hamt, cvxt_void(values[0]), NULL) == CVX_FLAG_OK);
    CVXTEST(t, cvxt_counter_vtab_comp > 0);
    cvxt_counter_vtab_comp = 0;
    CVXTEST(t, hamt_get(&hamt, cvxt_void(values[1]), NULL) == CVX_FLAG_NOT_FOUND);
    CVXTEST(t, cvxt_counter_vtab_comp == 0);

    cvxt_counter_vtab_comp = 0;

    hamt_drop(&hamt);
}

static void hamt_test_upsert_duplicate(struct cvxt_test *t)
{
    struct HAMT hamt;
    CVXTEST(t, hamt_init(&hamt, &int_vtabk, NULL) == CVX_FLAG_OK);

    for (size_t i = 0; i < 10; i++)
        CVXTEST(t, hamt_upsert(&hamt, cvxt_void(i), cvxt_void(1), NULL) == CVX_FLAG_OK);

    for (size_t i = 0; i < 10; i++)
    {
        void *out_val;
        CVXTEST(t, hamt_upsert(&hamt, cvxt_void(i), cvxt_void(2), &out_val) == CVX_FLAG_OK);
        CVXTEST(t, 1 == cvxt_int(out_val));
        CVXTEST(t, hamt_get(&hamt, cvxt_void(i), &out_val) == CVX_FLAG_OK);
        CVXTEST(t, 2 == cvxt_int(out_val));
    }

    hamt_drop(&hamt);
}

static void hamt_test_remove_vtab(struct cvxt_test *t)
{
    struct HAMT hamt;
    CVXTEST(t, hamt_init(&hamt, &int_vtabk, NULL) == CVX_FLAG_OK);

    hamt.vtabk = NULL;
    CVXTEST(t, hamt_remove(&hamt, NULL, NULL) == CVX_FLAG_VTAB);

    hamt_drop(&hamt);
}

static void hamt_tests_remove_empty(struct cvxt_test *t)
{
    struct HAMT hamt;
    CVXTEST(t, hamt_init(&hamt, &int_vtabk, NULL) == CVX_FLAG_OK);

    CVXTEST(t, hamt_remove(&hamt, NULL, NULL) == CVX_FLAG_NOT_FOUND);

    hamt_drop(&hamt);
}

static void hamt_tests_remove_single(struct cvxt_test *t)
{
    struct HAMT hamt;
    void *out = NULL;
    CVXTEST(t, hamt_init(&hamt, &int_vtabk, NULL) == CVX_FLAG_OK);

    CVXTEST(t, hamt_insert(&hamt, cvxt_void(10), cvxt_void(20)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_remove(&hamt, cvxt_void(10), &out) == CVX_FLAG_OK);
    CVXTEST(t, cvxt_int(out) == 20);
    CVXTEST(t, hamt.count == 0);
    CVXTEST(t, hamt.root == NULL);
    CVXTEST(t, hamt_remove(&hamt, cvxt_void(10), NULL) == CVX_FLAG_NOT_FOUND);

    // Usable again after becoming empty
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(10), cvxt_void(30)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_remove(&hamt, cvxt_void(10), NULL) == CVX_FLAG_OK);
    CVXTEST(t, hamt.root == NULL);

    hamt_drop(&hamt);
}

static void hamt_test_remove_not_found(struct cvxt_test *t)
{
    struct HAMTVtabK vtabk = {
        .comp = compare_void_as_int,
        .hash = hash_void_as_int_collide_5,
    };
    struct HAMT hamt;
    CVXTEST(t, hamt_init(&hamt, &vtabk, NULL) == CVX_FLAG_OK);

    // Single leaf with a different key
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(10), cvxt_void(10)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_remove(&hamt, cvxt_void(11), NULL) == CVX_FLAG_NOT_FOUND);

    // Chain without the key
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(20), cvxt_void(20)) == CVX_FLAG_OK);
    CVXTEST(t, hamt.root->type == CVX_HAMT_NODE_LEAF);
    CVXTEST(t, hamt.root->as.leaf.next != NULL);
    CVXTEST(t, hamt.root->as.leaf.next->key == cvxt_void(20));
    CVXTEST(t, hamt_remove(&hamt, cvxt_void(30), NULL) == CVX_FLAG_NOT_FOUND);

    // Internal node without the key's bit
    hamt_drop(&hamt);
    vtabk.hash = hash_void_as_int_ret_number;
    CVXTEST(t, hamt_init(&hamt, &vtabk, NULL) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(0b00001), cvxt_void(1)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(0b00010), cvxt_void(2)) == CVX_FLAG_OK);
    CVXTEST(t, hamt.root->type == CVX_HAMT_NODE_INTERNAL);
    CVXTEST(t, hamt_remove(&hamt, cvxt_void(0b00100), NULL) == CVX_FLAG_NOT_FOUND);
    CVXTEST(t, hamt.count == 2);

    hamt_drop(&hamt);
}

static void hamt_test_remove_chain(struct cvxt_test *t)
{
    struct HAMTVtabK vtabk = {
        .comp = compare_void_as_int,
        .hash = hash_void_collide_always,
    };
    struct HAMT hamt;
    void *out;
    CVXTEST(t, hamt_init(&hamt, &vtabk, NULL) == CVX_FLAG_OK);

    for (int i = 1; i <= 4; i++)
        CVXTEST(t, hamt_insert(&hamt, cvxt_void(i * 10), cvxt_void(i)) == CVX_FLAG_OK);

    // Middle, tail, then head of the chain
    CVXTEST(t, hamt_remove(&hamt, cvxt_void(30), &out) == CVX_FLAG_OK);
    CVXTEST(t, cvxt_int(out) == 3);
    CVXTEST(t, hamt_remove(&hamt, cvxt_void(40), &out) == CVX_FLAG_OK);
    CVXTEST(t, cvxt_int(out) == 4);
    CVXTEST(t, hamt_remove(&hamt, cvxt_void(10), &out) == CVX_FLAG_OK);
    CVXTEST(t, cvxt_int(out) == 1);

    CVXTEST(t, hamt.count == 1);
    CVXTEST(t, hamt.root->type == CVX_HAMT_NODE_LEAF);
    CVXTEST(t, hamt.root->as.leaf.key == cvxt_void(20));
    CVXTEST(t, hamt.root->as.leaf.next == NULL);
    CVXTEST(t, hamt_get(&hamt, cvxt_void(20), &out) == CVX_FLAG_OK);
    CVXTEST(t, cvxt_int(out) == 2);

    CVXTEST(t, hamt_remove(&hamt, cvxt_void(20), NULL) == CVX_FLAG_OK);
    CVXTEST(t, hamt.root == NULL);

    hamt_drop(&hamt);
}

static void hamt_test_remove_collapse(struct cvxt_test *t)
{
    struct HAMTVtabK vtabk = {
        .comp = compare_void_as_int,
        .hash = hash_void_as_int_ret_number,
    };
    struct HAMT hamt;
    void *out;
    CVXTEST(t, hamt_init(&hamt, &vtabk, NULL) == CVX_FLAG_OK);

    int a = 0b00001'00001'00001;
    int b = 0b00010'00001'00001;
    int c = 0b00000'00000'00010;

    // root -> [internal -> internal -> [a, b], c]
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(a), cvxt_void(1)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(b), cvxt_void(2)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(c), cvxt_void(3)) == CVX_FLAG_OK);
    CVXTEST(t, hamt.root->as.internal.children[0]->type == CVX_HAMT_NODE_INTERNAL);

    // a is pulled up through both single child internal nodes
    CVXTEST(t, hamt_remove(&hamt, cvxt_void(b), NULL) == CVX_FLAG_OK);
    CVXTEST(t, hamt.root->type == CVX_HAMT_NODE_INTERNAL);
    CVXTEST(t, cvx_popcount(hamt.root->as.internal.bitmap) == 2);
    CVXTEST(t, hamt.root->as.internal.children[0]->type == CVX_HAMT_NODE_LEAF);
    CVXTEST(t, hamt.root->as.internal.children[0]->as.leaf.key == cvxt_void(a));

    // The root collapses into a leaf
    CVXTEST(t, hamt_remove(&hamt, cvxt_void(c), NULL) == CVX_FLAG_OK);
    CVXTEST(t, hamt.root->type == CVX_HAMT_NODE_LEAF);
    CVXTEST(t, hamt.root->as.leaf.key == cvxt_void(a));

    // Splitting the collapsed leaf rebuilds the subtree
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(b), cvxt_void(2)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_get(&hamt, cvxt_void(a), &out) == CVX_FLAG_OK);
    CVXTEST(t, cvxt_int(out) == 1);
    CVXTEST(t, hamt_get(&hamt, cvxt_void(b), &out) == CVX_FLAG_OK);
    CVXTEST(t, cvxt_int(out) == 2);

    hamt_drop(&hamt);
}

static void hamt_test_remove_all(struct cvxt_test *t)
{
    struct HAMTVtabK vtabk = {
        .comp = compare_void_as_int,
        .hash = hash_void_as_int_collide_5,
    };
    struct HAMT hamt;
    void *out;
    CVXTEST(t, hamt_init(&hamt, &vtabk, NULL) == CVX_FLAG_OK);

    for (int i = 0; i < 1000; i++)
        CVXTEST(t, hamt_insert(&hamt, cvxt_void(i), cvxt_void(i)) == CVX_FLAG_OK);

    for (int i = 0; i < 1000; i += 2)
    {
        CVXTEST(t, hamt_remove(&hamt, cvxt_void(i), &out) == CVX_FLAG_OK);
        CVXTEST(t, cvxt_int(out) == i);
    }

    CVXTEST(t, hamt.count == 500);
    for (int i = 0; i < 1000; i++)
        CVXTEST(t,
                hamt_get(&hamt, cvxt_void(i), NULL) == (i % 2 ? CVX_FLAG_OK : CVX_FLAG_NOT_FOUND));

    for (int i = 1; i < 1000; i += 2)
        CVXTEST(t, hamt_remove(&hamt, cvxt_void(i), NULL) == CVX_FLAG_OK);

    CVXTEST(t, hamt.count == 0);
    CVXTEST(t, hamt.root == NULL);

    hamt_drop(&hamt);
}

static void hamt_test_remove_max_depth(struct cvxt_test *t)
{
    struct HAMTVtabK vtabk = {
        .comp = compare_void_as_int,
        .hash = hash_void_as_int_ret_number,
    };
    struct HAMT hamt;
    void *out;
    CVXTEST(t, hamt_init(&hamt, &vtabk, NULL) == CVX_FLAG_OK);

    uint32_t values[] = {
        0b10'11111'11111'11111'11111'11111'11111,
        0b11'11111'11111'11111'11111'11111'11111,
    };

    CVXTEST(t, hamt_insert(&hamt, cvxt_void(values[0]), cvxt_void(1234)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(values[1]), cvxt_void(4321)) == CVX_FLAG_OK);

    CVXTEST(t, hamt.root->type == CVX_HAMT_NODE_INTERNAL);
    CVXTEST(t, hamt.root->as.internal.children[0]->type == CVX_HAMT_NODE_INTERNAL);
    // and so on...

    CVXTEST(t, hamt_remove(&hamt, cvxt_void(values[1]), &out) == CVX_FLAG_OK);
    CVXTEST(t, cvxt_int(out) == 4321);
    CVXTEST(t, hamt.root->type == CVX_HAMT_NODE_LEAF);
    CVXTEST(t, hamt.root->as.leaf.val == cvxt_void(1234));

    hamt_drop(&hamt);
}

static void hamt_test_get_vtab(struct cvxt_test *t)
{
    struct HAMT hamt;
    CVXTEST(t, hamt_init(&hamt, &int_vtabk, NULL) == CVX_FLAG_OK);

    hamt.vtabk = NULL;
    CVXTEST(t, hamt_get(&hamt, NULL, NULL) == CVX_FLAG_VTAB);

    hamt_drop(&hamt);
}

static void hamt_test_get_empty(struct cvxt_test *t)
{
    struct HAMT hamt;
    CVXTEST(t, hamt_init(&hamt, &int_vtabk, NULL) == CVX_FLAG_OK);

    void *out = cvxt_void(1);
    CVXTEST(t, hamt_get(&hamt, cvxt_void(10), &out) == CVX_FLAG_NOT_FOUND);
    CVXTEST(t, out == cvxt_void(1));

    hamt.count = 1;
    CVXTEST(t, hamt_get(&hamt, cvxt_void(10), &out) == CVX_FLAG_NOT_FOUND);
    CVXTEST(t, out == cvxt_void(1));

    hamt.count = 0;
    hamt_drop(&hamt);
}

static void hamt_test_get_not_found_leaf(struct cvxt_test *t)
{
    struct HAMTVtabK vtabk = {
        .comp = compare_void_as_int,
        .hash = hash_void_as_int_collide_5,
    };
    struct HAMT hamt;
    void *out;
    CVXTEST(t, hamt_init(&hamt, &vtabk, NULL) == CVX_FLAG_OK);

    // Long chain of leaves
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(10), cvxt_void(10)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(20), cvxt_void(20)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(30), cvxt_void(30)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(40), cvxt_void(40)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(50), cvxt_void(50)) == CVX_FLAG_OK);
    CVXTEST(t, hamt.root->type == CVX_HAMT_NODE_LEAF);

    CVXTEST(t, hamt_get(&hamt, cvxt_void(100), &out) == CVX_FLAG_NOT_FOUND);

    hamt_drop(&hamt);
}

static void hamt_test_get_not_found_internal(struct cvxt_test *t)
{
    struct HAMTVtabK vtabk = {
        .comp = compare_void_as_int,
        .hash = hash_void_as_int_ret_number,
    };
    struct HAMT hamt;
    void *out;
    CVXTEST(t, hamt_init(&hamt, &vtabk, NULL) == CVX_FLAG_OK);

    // Not found after checking an internal node
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(0b100'01100), cvxt_void(10)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(0b101'01100), cvxt_void(20)) == CVX_FLAG_OK);
    CVXTEST(t, hamt.root->type == CVX_HAMT_NODE_INTERNAL);

    CVXTEST(t, hamt_get(&hamt, cvxt_void(0b101'00100), &out) == CVX_FLAG_NOT_FOUND);

    hamt_drop(&hamt);
}

static void hamt_test_get_max_depth(struct cvxt_test *t)
{
    struct HAMTVtabK vtabk = {
        .comp = compare_void_as_int,
        .hash = hash_void_as_int_ret_number,
    };
    struct HAMT hamt;
    void *out;
    CVXTEST(t, hamt_init(&hamt, &vtabk, NULL) == CVX_FLAG_OK);

    uint32_t values[] = {
        0b10'11111'11111'11111'11111'11111'11111,
        0b11'11111'11111'11111'11111'11111'11111,
    };

    CVXTEST(t, hamt_insert(&hamt, cvxt_void(values[0]), cvxt_void(1234)) == CVX_FLAG_OK);

    CVXTEST(t, hamt_get(&hamt, cvxt_void(values[0]), &out) == CVX_FLAG_OK);
    CVXTEST(t, cvxt_int(out) == 1234);
    CVXTEST(t, hamt_get(&hamt, cvxt_void(values[1]), &out) == CVX_FLAG_NOT_FOUND);

    CVXTEST(t, hamt_insert(&hamt, cvxt_void(values[1]), cvxt_void(4321)) == CVX_FLAG_OK);

    CVXTEST(t, hamt_get(&hamt, cvxt_void(values[1]), &out) == CVX_FLAG_OK);
    CVXTEST(t, cvxt_int(out) == 4321);

    hamt_drop(&hamt);
}

static void hamt_test_get_single_leaf(struct cvxt_test *t)
{
    struct HAMT hamt;
    CVXTEST(t, hamt_init(&hamt, &int_vtabk, NULL) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(10), cvxt_void(20)) == CVX_FLAG_OK);

    void *out;
    CVXTEST(t, hamt_get(&hamt, cvxt_void(10), &out) == CVX_FLAG_OK);
    CVXTEST(t, cvxt_int(out) == 20);

    CVXTEST(t, hamt_insert(&hamt, cvxt_void(30), cvxt_void(40)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_get(&hamt, cvxt_void(30), &out) == CVX_FLAG_OK);
    CVXTEST(t, cvxt_int(out) == 40);

    CVXTEST(t, hamt_insert(&hamt, cvxt_void(50), cvxt_void(60)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(70), cvxt_void(80)) == CVX_FLAG_OK);
    CVXTEST(t, hamt_get(&hamt, cvxt_void(70), &out) == CVX_FLAG_OK);
    CVXTEST(t, cvxt_int(out) == 80);

    hamt_drop(&hamt);
}

static void hamt_test_get_optional_out(struct cvxt_test *t)
{
    struct HAMT hamt;
    CVXTEST(t, hamt_init(&hamt, &int_vtabk, NULL) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, cvxt_void(10), cvxt_void(20)) == CVX_FLAG_OK);

    CVXTEST(t, hamt_get(&hamt, cvxt_void(10), NULL) == CVX_FLAG_OK);

    hamt_drop(&hamt);
}

static void prv_hamt_check_insert_alloc(struct cvxt_test *t, struct HAMTVtabK *vtabk, int *values,
                                        size_t values_len, int key, int allocs)
{
    for (int i = 0; i <= allocs; i++)
    {
        struct HAMT hamt;
        void *out;

        CVXT_MALLOC_RESET();
        CVXTEST(t, hamt_init(&hamt, vtabk, NULL) == CVX_FLAG_OK);

        for (size_t j = 0; j < values_len; j++)
            CVXTEST(t,
                    hamt_insert(&hamt, cvxt_void(values[j]), cvxt_void(values[j])) == CVX_FLAG_OK);

        size_t count = hamt.count;

        CVXT_MALLOC_FAIL_AFTER(i);
        enum cvx_flags flag = hamt_insert(&hamt, cvxt_void(key), cvxt_void(key));
        CVXT_MALLOC_RESET();

        if (i < allocs)
        {
            CVXTEST(t, flag == CVX_FLAG_ALLOC);
            CVXTEST(t, hamt.count == count);
            CVXTEST(t, hamt_get(&hamt, cvxt_void(key), NULL) != CVX_FLAG_OK);
        }
        else
        {
            CVXTEST(t, flag == CVX_FLAG_OK);
            CVXTEST(t, hamt.count == count + 1);
            CVXTEST(t, hamt_get(&hamt, cvxt_void(key), &out) == CVX_FLAG_OK);
            CVXTEST(t, cvxt_int(out) == key);
        }

        for (size_t j = 0; j < values_len; j++)
        {
            CVXTEST(t, hamt_get(&hamt, cvxt_void(values[j]), &out) == CVX_FLAG_OK);
            CVXTEST(t, cvxt_int(out) == values[j]);
        }

        hamt_drop(&hamt);
    }
}

static void hamt_test_alloc_insert_empty(struct cvxt_test *t)
{
    // Leaf at the root
    prv_hamt_check_insert_alloc(t, &int_vtabk, NULL, 0, 10, 1);
}

static void hamt_test_alloc_insert_chain(struct cvxt_test *t)
{
    struct HAMTVtabK vtabk = {
        .comp = compare_void_as_int,
        .hash = hash_void_collide_always,
    };
    int values[] = { 10, 20 };

    // Entry appended to the end of the chain
    prv_hamt_check_insert_alloc(t, &vtabk, values, 2, 30, 1);
}

static void hamt_test_alloc_insert_split(struct cvxt_test *t)
{
    struct HAMTVtabK vtabk = {
        .comp = compare_void_as_int,
        .hash = hash_void_as_int_ret_number,
    };
    int values[] = { 0b00001 };

    // Leaf, then one internal node and its children
    prv_hamt_check_insert_alloc(t, &vtabk, values, 1, 0b00010, 3);
}

static void hamt_test_alloc_insert_split_deep(struct cvxt_test *t)
{
    struct HAMTVtabK vtabk = {
        .comp = compare_void_as_int,
        .hash = hash_void_as_int_ret_number,
    };
    int values[] = { 0b00001'00001'00001'00001 };

    // Leaf, then four nested internal nodes and their children
    prv_hamt_check_insert_alloc(t, &vtabk, values, 1, 0b00010'00001'00001'00001, 9);
}

static void hamt_test_alloc_insert_internal(struct cvxt_test *t)
{
    struct HAMTVtabK vtabk = {
        .comp = compare_void_as_int,
        .hash = hash_void_as_int_ret_number,
    };

    // clang-format off
    int values[] = {
        0b10100'01000'01000'01000'11010,
        0b10100'01000'01000'01010'11010,
        0b10100'01000'01001'01010'11010,
        0b10100'01000'01011'01010'11010,
        0b10100'01001'01000'01010'11010,
        0b10100'01011'01000'01010'11010,
        0b10100'01000'01001'01010'10110,
        0b10100'01001'01001'01010'10110,
        0b10100'01011'01001'01010'10110,
        0b10100'01111'01001'01010'10110,
        0b10101'01111'01001'01010'10110,
        0b10110'01111'01001'01010'10110,
    };
    // clang-format on

    // Leaf, then the realloc of the internal node children at depth 4
    prv_hamt_check_insert_alloc(t, &vtabk, values, sizeof(values) / sizeof(values[0]),
                                0b11110'01111'01001'01010'10110, 2);
}

static void hamt_test_alloc_vtabs(struct cvxt_test *t)
{
    struct HAMT hamt;
    struct HAMTVtabK vtabk = {
        .comp = compare_void_as_char_ptr,
        .copy = copy_void_as_str,
        .drop = drop_void_simple_free,
        .hash = hash_void_as_char_ptr,
    };
    struct HAMTVtabV vtabv = {
        .copy = copy_void_as_str,
        .drop = drop_void_simple_free,
    };

    CVXTEST(t, hamt_init(&hamt, &vtabk, &vtabv) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, strdup("Hello"), strdup("World")) == CVX_FLAG_OK);

    char *s1 = strdup("Hello");
    char *s2 = strdup("World");
    CVXTEST(t, hamt_insert(&hamt, s1, s2) == CVX_FLAG_DUPLICATE);
    CVXTEST(t, hamt_upsert(&hamt, s1, s2, NULL) == CVX_FLAG_OK);

    hamt_drop(&hamt);
}

static void hamt_test_alloc_remove_vtabs(struct cvxt_test *t)
{
    struct HAMT hamt;
    struct HAMTVtabK vtabk = {
        .comp = compare_void_as_char_ptr,
        .copy = copy_void_as_str,
        .drop = drop_void_simple_free,
        .hash = hash_void_as_char_ptr,
    };
    struct HAMTVtabV vtabv = {
        .copy = copy_void_as_str,
        .drop = drop_void_simple_free,
    };
    void *out;

    CVXTEST(t, hamt_init(&hamt, &vtabk, &vtabv) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, strdup("Hello"), strdup("World")) == CVX_FLAG_OK);
    CVXTEST(t, hamt_insert(&hamt, strdup("Foo"), strdup("Bar")) == CVX_FLAG_OK);

    // The stored key is dropped, the value is handed over
    CVXTEST(t, hamt_remove(&hamt, "Hello", &out) == CVX_FLAG_OK);
    CVXTEST(t, strcmp(out, "World") == 0);
    free(out);

    // Both the stored key and value are dropped
    CVXTEST(t, hamt_remove(&hamt, "Foo", NULL) == CVX_FLAG_OK);
    CVXTEST(t, hamt.root == NULL);

    hamt_drop(&hamt);
}

// clang-format off
CVXT_SUITE(cvx_hamt_tests_init,
    hamt_test_init_validation,
    hamt_test_init_state,
)
CVXT_SUITE(cvx_hamt_tests_drop,
    hamt_test_drop,
)
CVXT_SUITE(cvx_hamt_tests_clone,
    hamt_test_clone,
)
CVXT_SUITE(cvx_hamt_tests_insert,
    hamt_test_insert_validation,
    hamt_test_insert_single,
    hamt_test_insert_collide_single,
    hamt_test_insert_duplicate,
    hamt_test_insert_root_split,
    hamt_test_insert_make_subtree,
    hamt_test_insert_max_depth,
)
CVXT_SUITE(cvx_hamt_tests_upsert,
    hamt_test_upsert_duplicate,
)
CVXT_SUITE(cvx_hamt_tests_remove,
    hamt_test_remove_vtab,
    hamt_tests_remove_empty,
    hamt_tests_remove_single,
    hamt_test_remove_not_found,
    hamt_test_remove_chain,
    hamt_test_remove_collapse,
    hamt_test_remove_all,
    hamt_test_remove_max_depth,
)
CVXT_SUITE(cvx_hamt_tests_get,
    hamt_test_get_empty,
    hamt_test_get_vtab,
    hamt_test_get_not_found_leaf,
    hamt_test_get_not_found_internal,
    hamt_test_get_max_depth,
    hamt_test_get_single_leaf,
    hamt_test_get_optional_out,
)
CVXT_SUITE(cvx_hamt_alloc,
    hamt_test_alloc_insert_empty,
    hamt_test_alloc_insert_chain,
    hamt_test_alloc_insert_split,
    hamt_test_alloc_insert_split_deep,
    hamt_test_alloc_insert_internal,
    hamt_test_alloc_vtabs,
    hamt_test_alloc_remove_vtabs,
)
CVXT_SUITE(cvx_hamt_misc,
    hamt_test_no_comp_on_different_hash,
)

CVXT_MAIN(HAMT,
    cvx_hamt_tests_init,
    cvx_hamt_tests_drop,
    cvx_hamt_tests_clone,
    cvx_hamt_tests_insert,
    cvx_hamt_tests_upsert,
    cvx_hamt_tests_remove,
    cvx_hamt_tests_get,
    cvx_hamt_alloc,
    cvx_hamt_misc,
)
// clang-format on
