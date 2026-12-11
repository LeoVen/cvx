#include "cvx/flags.h"
#include "cvxt_alloc.h"
#include "cvxt_funcs.h"
#include "cvxt_test.h"
#include "dynamic_array.h"
#include <stdbool.h>
#include <stdint.h>

static void dynamic_array_init_state(struct cvxt_test *t)
{
    struct DynamicArray arr;
    CVXTEST(t, da_init(&arr, NULL, 0) == CVX_FLAG_OK);
    CVXTEST(t, arr.buffer == NULL);
    CVXTEST(t, arr.capacity == 0);
    CVXTEST(t, arr.count == 0);
    CVXTEST(t, arr.vtabv == NULL);

    da_drop(&arr);

    struct DynamicArrayVtabV vtabv = { 0 };
    CVXTEST(t, da_init(&arr, &vtabv, 10) == CVX_FLAG_OK);
    CVXTEST(t, arr.buffer != NULL);
    CVXTEST(t, arr.capacity == 10);
    CVXTEST(t, arr.count == 0);
    CVXTEST(t, arr.vtabv == &vtabv);

    da_drop(&arr);
}

static void dynamic_array_drop(struct cvxt_test *t)
{
    da_drop(NULL);

    // empty, no vtabv
    struct DynamicArray arr;
    CVXTEST(t, da_init(&arr, NULL, 100) == CVX_FLAG_OK);
    da_drop(&arr);
    CVXTEST(t, arr.buffer == NULL);
    CVXTEST(t, arr.count == 0);
    CVXTEST(t, arr.capacity == 0);

    struct DynamicArrayVtabV vtabv = {
        .comp = compare_void_as_char_ptr,
        .drop = drop_void_simple_free,
    };

    // vtabv->drop
    CVXTEST(t, da_init(&arr, &vtabv, 10) == CVX_FLAG_OK);
    CVXTEST(t, da_push(&arr, arr.count, strdup("Foo")) == CVX_FLAG_OK);
    CVXTEST(t, da_push(&arr, arr.count, strdup("Bar")) == CVX_FLAG_OK);
    CVXTEST(t, da_push(&arr, arr.count, strdup("Baz")) == CVX_FLAG_OK);
    CVXTEST(t, da_push(&arr, arr.count, strdup("Alice")) == CVX_FLAG_OK);
    CVXTEST(t, da_push(&arr, arr.count, strdup("Bob")) == CVX_FLAG_OK);
    da_drop(&arr);
}

static void dynamic_array_clone(struct cvxt_test *t)
{
    da_drop(NULL);

    struct DynamicArray arr, clone;
    struct DynamicArrayVtabV vtabv = { 0 };

    // empty case
    CVXTEST(t, da_init(&arr, &vtabv, 0) == CVX_FLAG_OK);
    CVXTEST(t, da_clone(&arr, &clone) == CVX_FLAG_OK);
    CVXTEST(t, clone.buffer == NULL);
    CVXTEST(t, clone.capacity == 0);
    CVXTEST(t, clone.count == 0);
    CVXTEST(t, arr.vtabv == clone.vtabv);
    da_drop(&arr);
    da_drop(&clone);

    // non-empty, no vtabv
    CVXTEST(t, da_init(&arr, NULL, 0) == CVX_FLAG_OK);
    for (size_t i = 1; i <= 4; i++)
        CVXTEST(t, da_push(&arr, arr.count, cvxt_void(i * 10)) == CVX_FLAG_OK);

    CVXTEST(t, da_clone(&arr, &clone) == CVX_FLAG_OK);
    CVXTEST(t, arr.count == clone.count);
    for (size_t i = 0; i < arr.count; i++)
        CVXTEST(t, arr.buffer[i] == clone.buffer[i]);
    da_drop(&arr);
    da_drop(&clone);

    // vtabv->clone
    vtabv.drop = drop_void_simple_free;
    vtabv.copy = copy_void_as_str;
    CVXTEST(t, da_init(&arr, &vtabv, 10) == CVX_FLAG_OK);
    CVXTEST(t, da_push(&arr, arr.count, strdup("Foo")) == CVX_FLAG_OK);
    CVXTEST(t, da_push(&arr, arr.count, strdup("Bar")) == CVX_FLAG_OK);
    CVXTEST(t, da_push(&arr, arr.count, strdup("Baz")) == CVX_FLAG_OK);
    CVXTEST(t, da_clone(&arr, &clone) == CVX_FLAG_OK);
    CVXTEST(t, arr.vtabv == clone.vtabv);
    for (size_t i = 0; i < arr.count; i++)
        CVXTEST(t, strcmp(arr.buffer[i], clone.buffer[i]) == 0);

    da_drop(&arr);
    da_drop(&clone);
}

static void dynamic_array_clone_capacity(struct cvxt_test *t)
{
    struct DynamicArray arr, clone;

    // empty with spare capacity
    CVXTEST(t, da_init(&arr, NULL, 50) == CVX_FLAG_OK);
    CVXTEST(t, da_clone(&arr, &clone) == CVX_FLAG_OK);
    CVXTEST(t, clone.buffer == NULL);
    CVXTEST(t, clone.capacity == 0);
    CVXTEST(t, clone.count == 0);
    da_drop(&arr);
    da_drop(&clone);

    // only the elements are allocated, not the slack
    CVXTEST(t, da_init(&arr, NULL, 100) == CVX_FLAG_OK);
    for (size_t i = 0; i < 3; i++)
        CVXTEST(t, da_push(&arr, arr.count, cvxt_void(i)) == CVX_FLAG_OK);
    CVXTEST(t, da_clone(&arr, &clone) == CVX_FLAG_OK);
    CVXTEST(t, clone.capacity == 3);
    CVXTEST(t, clone.count == 3);
    for (size_t i = 0; i < 3; i++)
        CVXTEST(t, clone.buffer[i] == cvxt_void(i));

    // the clone grows normally
    CVXTEST(t, da_push(&clone, clone.count, cvxt_void(3)) == CVX_FLAG_OK);
    CVXTEST(t, clone.count == 4);
    CVXTEST(t, clone.capacity >= 4);
    da_drop(&arr);
    da_drop(&clone);
}

static void dynamic_array_clone_alloc(struct cvxt_test *t)
{
    struct DynamicArray arr, clone;

    CVXTEST(t, da_init(&arr, NULL, 0) == CVX_FLAG_OK);
    CVXTEST(t, da_push(&arr, arr.count, cvxt_void(1)) == CVX_FLAG_OK);

    CVXT_MALLOC_FAIL_NEXT();
    CVXTEST(t, da_clone(&arr, &clone) == CVX_FLAG_ALLOC);
    CVXT_MALLOC_RESET();
    CVXTEST(t, clone.buffer == NULL);
    CVXTEST(t, clone.count == 0);

    da_drop(&arr);
    da_drop(&clone);
}

static void dynamic_array_push(struct cvxt_test *t)
{
    struct DynamicArray arr;

    // out of range
    CVXTEST(t, da_init(&arr, NULL, 0) == CVX_FLAG_OK);
    CVXTEST(t, da_push(&arr, arr.count + 1, NULL) == CVX_FLAG_RANGE);
    da_drop(&arr);

    // front
    CVXTEST(t, da_init(&arr, NULL, 0) == CVX_FLAG_OK);
    for (size_t i = 1; i <= 4; i++)
        CVXTEST(t, da_push(&arr, 0, cvxt_void(i * 10)) == CVX_FLAG_OK);
    for (size_t i = 4; i >= 1; i--)
        CVXTEST(t, arr.buffer[4 - i] == cvxt_void(i * 10));
    da_drop(&arr);

    // back
    CVXTEST(t, da_init(&arr, NULL, 0) == CVX_FLAG_OK);
    for (size_t i = 0; i < 4; i++)
        CVXTEST(t, da_push(&arr, arr.count, cvxt_void(i * 10)) == CVX_FLAG_OK);
    for (size_t i = 0; i < 4; i++)
        CVXTEST(t, arr.buffer[i] == cvxt_void(i * 10));
    da_drop(&arr);

    // middle
    CVXTEST(t, da_init(&arr, NULL, 0) == CVX_FLAG_OK);
    for (size_t i = 0; i < 10; i++)
        CVXTEST(t, da_push(&arr, arr.count, cvxt_void(i * 10)) == CVX_FLAG_OK);
    size_t idx[] = { 3, 4, 6, 7, 8 };
    for (size_t i = 0; i < sizeof(idx) / sizeof(idx[0]); i++)
        CVXTEST(t, da_push(&arr, idx[i], cvxt_void(idx[i])) == CVX_FLAG_OK);
    for (size_t i = 0; i < sizeof(idx) / sizeof(idx[0]); i++)
        CVXTEST(t, arr.buffer[idx[i]] == cvxt_void(idx[i]));
    CVXTEST(t, arr.buffer[0] == cvxt_void(0));
    CVXTEST(t, arr.buffer[1] == cvxt_void(10));
    CVXTEST(t, arr.buffer[2] == cvxt_void(20));
    CVXTEST(t, arr.buffer[5] == cvxt_void(30));
    CVXTEST(t, arr.buffer[9] == cvxt_void(40));
    CVXTEST(t, arr.buffer[10] == cvxt_void(50));
    CVXTEST(t, arr.buffer[arr.count - 1] == cvxt_void(90));
    da_drop(&arr);

    // grow
    CVXTEST(t, da_init(&arr, NULL, 0) == CVX_FLAG_OK);
    for (size_t i = 0; i < 100; i++)
        CVXTEST(t, da_push(&arr, arr.count, cvxt_void(i)) == CVX_FLAG_OK);
    da_drop(&arr);
}

static void dynamic_array_pop(struct cvxt_test *t)
{
    struct DynamicArray arr;

    // empty
    CVXTEST(t, da_init(&arr, NULL, 0) == CVX_FLAG_OK);
    CVXTEST(t, da_pop(&arr, 0, NULL) == CVX_FLAG_RANGE);
    da_drop(&arr);

    // out of range
    CVXTEST(t, da_init(&arr, NULL, 0) == CVX_FLAG_OK);
    CVXTEST(t, da_push(&arr, arr.count, NULL) == CVX_FLAG_OK);
    CVXTEST(t, da_pop(&arr, arr.count, NULL) == CVX_FLAG_RANGE);
    da_drop(&arr);

    // front
    CVXTEST(t, da_init(&arr, NULL, 0) == CVX_FLAG_OK);
    for (size_t i = 0; i < 8; i++)
        CVXTEST(t, da_push(&arr, arr.count, cvxt_void(i * 10)) == CVX_FLAG_OK);
    for (size_t i = 0; i < 8; i++)
    {
        void *out;
        CVXTEST(t, da_pop(&arr, 0, &out) == CVX_FLAG_OK);
        CVXTEST(t, cvxt_void(i * 10) == out);
        CVXTEST(t, arr.count == 8 - (i + 1));
    }
    da_drop(&arr);

    // back
    CVXTEST(t, da_init(&arr, NULL, 0) == CVX_FLAG_OK);
    for (size_t i = 0; i < 8; i++)
        CVXTEST(t, da_push(&arr, arr.count, cvxt_void(i * 10)) == CVX_FLAG_OK);
    for (size_t i = 0; i < 8; i++)
    {
        void *out;
        CVXTEST(t, da_pop(&arr, arr.count - 1, &out) == CVX_FLAG_OK);
        CVXTEST(t, cvxt_void((8 - (i + 1)) * 10) == out);
        CVXTEST(t, arr.count == 8 - (i + 1));
    }
    da_drop(&arr);

    // middle
    CVXTEST(t, da_init(&arr, NULL, 0) == CVX_FLAG_OK);
    for (size_t i = 0; i < 8; i++)
        CVXTEST(t, da_push(&arr, arr.count, cvxt_void(i * 10)) == CVX_FLAG_OK);
    void *out;
    CVXTEST(t, da_pop(&arr, 1, &out) == CVX_FLAG_OK);
    CVXTEST(t, cvxt_void(10) == out);
    CVXTEST(t, da_pop(&arr, 2, &out) == CVX_FLAG_OK);
    CVXTEST(t, cvxt_void(30) == out);
    CVXTEST(t, da_pop(&arr, 2, &out) == CVX_FLAG_OK);
    CVXTEST(t, cvxt_void(40) == out);
    CVXTEST(t, da_pop(&arr, 4, &out) == CVX_FLAG_OK);
    CVXTEST(t, cvxt_void(70) == out);
    CVXTEST(t, arr.buffer[0] == cvxt_void(0));
    CVXTEST(t, arr.buffer[2] == cvxt_void(50));
    CVXTEST(t, arr.buffer[arr.count - 1] == cvxt_void(60));
    da_drop(&arr);
}

static void dynamic_array_pop_vtab(struct cvxt_test *t)
{
    // TODO:
}

static void dynamic_array_seq_push(struct cvxt_test *t)
{
    struct DynamicArray arr;
    void *values[] = { cvxt_void(1), cvxt_void(2), cvxt_void(3) };

    // out of range
    CVXTEST(t, da_init(&arr, NULL, 0) == CVX_FLAG_OK);
    CVXTEST(t, da_seq_push(&arr, 1, values, 3) == CVX_FLAG_RANGE);
    da_drop(&arr);

    // nothing to push
    CVXTEST(t, da_init(&arr, NULL, 0) == CVX_FLAG_OK);
    CVXTEST(t, da_seq_push(&arr, 0, values, 0) == CVX_FLAG_OK);
    CVXTEST(t, arr.buffer == NULL);
    CVXTEST(t, arr.count == 0);
    da_drop(&arr);

    // middle
    CVXTEST(t, da_init(&arr, NULL, 0) == CVX_FLAG_OK);
    CVXTEST(t, da_push(&arr, arr.count, cvxt_void(0)) == CVX_FLAG_OK);
    CVXTEST(t, da_push(&arr, arr.count, cvxt_void(4)) == CVX_FLAG_OK);
    CVXTEST(t, da_seq_push(&arr, 1, values, 3) == CVX_FLAG_OK);
    CVXTEST(t, arr.count == 5);
    for (size_t i = 0; i < 5; i++)
        CVXTEST(t, arr.buffer[i] == cvxt_void(i));
    da_drop(&arr);
}

static void dynamic_array_seq_push_growth(struct cvxt_test *t)
{
    struct DynamicArray arr;
    void *values[100];
    for (size_t i = 0; i < 100; i++)
        values[i] = cvxt_void(i);

    // small push grows to the minimum size
    CVXTEST(t, da_init(&arr, NULL, 0) == CVX_FLAG_OK);
    CVXTEST(t, da_seq_push(&arr, 0, values, 3) == CVX_FLAG_OK);
    CVXTEST(t, arr.capacity == CVX_BUFFER_MIN_SIZE);
    da_drop(&arr);

    // large push grows straight to the needed size with a single allocation
    CVXTEST(t, da_init(&arr, NULL, 0) == CVX_FLAG_OK);
    CVXT_MALLOC_RESET();
    CVXTEST(t, da_seq_push(&arr, 0, values, 100) == CVX_FLAG_OK);
    CVXTEST(t, CVXT_MALLOC_COUNT() == 1);
    CVXTEST(t, arr.capacity == 100);
    CVXTEST(t, arr.count == 100);
    for (size_t i = 0; i < 100; i++)
        CVXTEST(t, arr.buffer[i] == cvxt_void(i));

    // push past a full buffer uses the growth rate
    CVXTEST(t, da_push(&arr, arr.count, cvxt_void(100)) == CVX_FLAG_OK);
    CVXTEST(t, arr.capacity == (size_t)(100 * (CVX_BUFFER_GROWTH_RATE)));
    da_drop(&arr);

    // allocation failure leaves the array unchanged
    CVXTEST(t, da_init(&arr, NULL, 0) == CVX_FLAG_OK);
    CVXT_MALLOC_FAIL_NEXT();
    CVXTEST(t, da_seq_push(&arr, 0, values, 100) == CVX_FLAG_ALLOC);
    CVXT_MALLOC_RESET();
    CVXTEST(t, arr.buffer == NULL);
    CVXTEST(t, arr.capacity == 0);
    CVXTEST(t, arr.count == 0);
    da_drop(&arr);
}

static void dynamic_array_append(struct cvxt_test *t)
{
    struct DynamicArray arr, src;

    // empty source
    CVXTEST(t, da_init(&arr, NULL, 0) == CVX_FLAG_OK);
    CVXTEST(t, da_init(&src, NULL, 0) == CVX_FLAG_OK);
    CVXTEST(t, da_append(&arr, &src) == CVX_FLAG_OK);
    CVXTEST(t, arr.buffer == NULL);
    CVXTEST(t, arr.count == 0);
    da_drop(&arr);
    da_drop(&src);

    // large append grows straight to the needed size with a single allocation
    CVXTEST(t, da_init(&arr, NULL, 0) == CVX_FLAG_OK);
    CVXTEST(t, da_init(&src, NULL, 0) == CVX_FLAG_OK);
    for (size_t i = 0; i < 10; i++)
        CVXTEST(t, da_push(&arr, arr.count, cvxt_void(i)) == CVX_FLAG_OK);
    for (size_t i = 10; i < 200; i++)
        CVXTEST(t, da_push(&src, src.count, cvxt_void(i)) == CVX_FLAG_OK);
    CVXT_MALLOC_RESET();
    CVXTEST(t, da_append(&arr, &src) == CVX_FLAG_OK);
    CVXTEST(t, CVXT_MALLOC_COUNT() == 1);
    CVXTEST(t, arr.capacity == 200);
    CVXTEST(t, arr.count == 200);
    for (size_t i = 0; i < 200; i++)
        CVXTEST(t, arr.buffer[i] == cvxt_void(i));
    da_drop(&arr);
    da_drop(&src);

    // allocation failure leaves the array unchanged
    CVXTEST(t, da_init(&arr, NULL, 0) == CVX_FLAG_OK);
    CVXTEST(t, da_init(&src, NULL, 0) == CVX_FLAG_OK);
    CVXTEST(t, da_push(&arr, arr.count, cvxt_void(1)) == CVX_FLAG_OK);
    for (size_t i = 0; i < 20; i++)
        CVXTEST(t, da_push(&src, src.count, cvxt_void(i)) == CVX_FLAG_OK);
    void **buffer = arr.buffer;
    size_t capacity = arr.capacity;
    CVXT_MALLOC_FAIL_NEXT();
    CVXTEST(t, da_append(&arr, &src) == CVX_FLAG_ALLOC);
    CVXT_MALLOC_RESET();
    CVXTEST(t, arr.buffer == buffer);
    CVXTEST(t, arr.capacity == capacity);
    CVXTEST(t, arr.count == 1);
    da_drop(&arr);
    da_drop(&src);
}

static void dynamic_array_append_vtab(struct cvxt_test *t)
{
    struct DynamicArray arr, src;
    struct DynamicArrayVtabV vtabv = {
        .comp = compare_void_as_char_ptr,
        .copy = copy_void_as_str,
        .drop = drop_void_simple_free,
    };

    CVXTEST(t, da_init(&arr, &vtabv, 0) == CVX_FLAG_OK);
    CVXTEST(t, da_init(&src, &vtabv, 0) == CVX_FLAG_OK);
    CVXTEST(t, da_push(&arr, arr.count, strdup("Foo")) == CVX_FLAG_OK);
    CVXTEST(t, da_push(&src, src.count, strdup("Bar")) == CVX_FLAG_OK);
    CVXTEST(t, da_push(&src, src.count, strdup("Baz")) == CVX_FLAG_OK);

    // elements are deep copied, both arrays own theirs
    CVXTEST(t, da_append(&arr, &src) == CVX_FLAG_OK);
    CVXTEST(t, arr.count == 3);
    CVXTEST(t, src.count == 2);
    CVXTEST(t, strcmp(arr.buffer[1], "Bar") == 0);
    CVXTEST(t, strcmp(arr.buffer[2], "Baz") == 0);
    CVXTEST(t, arr.buffer[1] != src.buffer[0]);
    CVXTEST(t, arr.buffer[2] != src.buffer[1]);

    da_drop(&arr);
    da_drop(&src);
}

// clang-format off
CVXT_SUITE(cvx_dynamic_array_tests_init,
    dynamic_array_init_state,
)
CVXT_SUITE(cvx_dynamic_array_tests_drop,
    dynamic_array_drop,
)
CVXT_SUITE(cvx_dynamic_array_tests_clone,
    dynamic_array_clone,
    dynamic_array_clone_capacity,
    dynamic_array_clone_alloc,
)
CVXT_SUITE(cvx_dynamic_array_tests_push,
    dynamic_array_push,
)
CVXT_SUITE(cvx_dynamic_array_tests_pop,
    dynamic_array_pop,
    dynamic_array_pop_vtab,
)
CVXT_SUITE(cvx_dynamic_array_tests_seq_push,
    dynamic_array_seq_push,
    dynamic_array_seq_push_growth,
)
CVXT_SUITE(cvx_dynamic_array_tests_append,
    dynamic_array_append,
    dynamic_array_append_vtab,
)

CVXT_MAIN(DynamicArray,
    cvx_dynamic_array_tests_init,
    cvx_dynamic_array_tests_drop,
    cvx_dynamic_array_tests_clone,
    cvx_dynamic_array_tests_push,
    cvx_dynamic_array_tests_pop,
    cvx_dynamic_array_tests_seq_push,
    cvx_dynamic_array_tests_append,
)
// clang-format on
