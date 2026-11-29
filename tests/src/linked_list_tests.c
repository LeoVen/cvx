#include "cvx/flags.h"
#include "cvxt_alloc.h"
#include "cvxt_funcs.h"
#include "cvxt_test.h"
#include "doubly_linked_list.h"
#include "singly_linked_list.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static struct SinglyLinkedListVtabV sll_str_vtabv = {
    .comp = compare_void_as_char_ptr,
    .copy = copy_void_as_str,
    .drop = drop_void_simple_free,
};

static struct DoublyLinkedListVtabV dll_str_vtabv = {
    .comp = compare_void_as_char_ptr,
    .copy = copy_void_as_str,
    .drop = drop_void_simple_free,
};

static void linked_list_node_layout(struct cvxt_test *t)
{
    // Links come first so traversals stay in the node's first cache line
    CVXTEST(t, offsetof(struct SinglyLinkedListNode, next) == 0);
    CVXTEST(t, offsetof(struct SinglyLinkedListNode, value) == sizeof(void *));
    CVXTEST(t, offsetof(struct DoublyLinkedListNode, next) == 0);
    CVXTEST(t, offsetof(struct DoublyLinkedListNode, prev) == sizeof(void *));
    CVXTEST(t, offsetof(struct DoublyLinkedListNode, value) == 2 * sizeof(void *));
}

static void singly_linked_list_drop(struct cvxt_test *t)
{
    sll_drop(NULL);

    struct SinglyLinkedList list;

    // no vtabv
    CVXTEST(t, sll_init(&list, NULL) == CVX_FLAG_OK);
    for (size_t i = 0; i < 4; i++)
        CVXTEST(t, sll_push(&list, list.count, cvxt_void(i)) == CVX_FLAG_OK);
    sll_drop(&list);
    CVXTEST(t, list.head == NULL);
    CVXTEST(t, list.tail == NULL);
    CVXTEST(t, list.count == 0);

    // vtabv->drop
    CVXTEST(t, sll_init(&list, &sll_str_vtabv) == CVX_FLAG_OK);
    CVXTEST(t, sll_push(&list, list.count, strdup("Foo")) == CVX_FLAG_OK);
    CVXTEST(t, sll_push(&list, list.count, strdup("Bar")) == CVX_FLAG_OK);
    CVXTEST(t, sll_push(&list, list.count, strdup("Baz")) == CVX_FLAG_OK);
    sll_drop(&list);
    CVXTEST(t, list.head == NULL);
    CVXTEST(t, list.count == 0);
}

static void doubly_linked_list_drop(struct cvxt_test *t)
{
    dll_drop(NULL);

    struct DoublyLinkedList list;

    // no vtabv
    CVXTEST(t, dll_init(&list, NULL) == CVX_FLAG_OK);
    for (size_t i = 0; i < 4; i++)
        CVXTEST(t, dll_push(&list, list.count, cvxt_void(i)) == CVX_FLAG_OK);
    dll_drop(&list);
    CVXTEST(t, list.head == NULL);
    CVXTEST(t, list.tail == NULL);
    CVXTEST(t, list.count == 0);

    // vtabv->drop
    CVXTEST(t, dll_init(&list, &dll_str_vtabv) == CVX_FLAG_OK);
    CVXTEST(t, dll_push(&list, list.count, strdup("Foo")) == CVX_FLAG_OK);
    CVXTEST(t, dll_push(&list, list.count, strdup("Bar")) == CVX_FLAG_OK);
    CVXTEST(t, dll_push(&list, list.count, strdup("Baz")) == CVX_FLAG_OK);
    dll_drop(&list);
    CVXTEST(t, list.head == NULL);
    CVXTEST(t, list.count == 0);
}

static void singly_linked_list_clone(struct cvxt_test *t)
{
    struct SinglyLinkedList list, clone;

    // empty
    CVXTEST(t, sll_init(&list, NULL) == CVX_FLAG_OK);
    CVXTEST(t, sll_clone(&list, &clone) == CVX_FLAG_OK);
    CVXTEST(t, clone.head == NULL);
    CVXTEST(t, clone.count == 0);
    sll_drop(&list);
    sll_drop(&clone);

    // no vtabv, values are shallow copied
    CVXTEST(t, sll_init(&list, NULL) == CVX_FLAG_OK);
    for (size_t i = 0; i < 4; i++)
        CVXTEST(t, sll_push(&list, list.count, cvxt_void(i * 10)) == CVX_FLAG_OK);
    CVXTEST(t, sll_clone(&list, &clone) == CVX_FLAG_OK);
    CVXTEST(t, clone.count == 4);
    CVXTEST(t, clone.head != list.head);
    size_t i = 0;
    for (struct SinglyLinkedListNode *node = clone.head; node; node = node->next, i++)
        CVXTEST(t, node->value == cvxt_void(i * 10));
    CVXTEST(t, i == 4);
    sll_drop(&list);
    sll_drop(&clone);

    // vtabv->copy, values are deep copied
    CVXTEST(t, sll_init(&list, &sll_str_vtabv) == CVX_FLAG_OK);
    CVXTEST(t, sll_push(&list, list.count, strdup("Foo")) == CVX_FLAG_OK);
    CVXTEST(t, sll_push(&list, list.count, strdup("Bar")) == CVX_FLAG_OK);
    CVXTEST(t, sll_clone(&list, &clone) == CVX_FLAG_OK);
    CVXTEST(t, clone.vtabv == list.vtabv);
    CVXTEST(t, clone.count == 2);
    CVXTEST(t, clone.head->value != list.head->value);
    CVXTEST(t, strcmp(clone.head->value, "Foo") == 0);
    CVXTEST(t, strcmp(clone.tail->value, "Bar") == 0);
    sll_drop(&list);
    sll_drop(&clone);
}

static void doubly_linked_list_clone(struct cvxt_test *t)
{
    struct DoublyLinkedList list, clone;

    // empty
    CVXTEST(t, dll_init(&list, NULL) == CVX_FLAG_OK);
    CVXTEST(t, dll_clone(&list, &clone) == CVX_FLAG_OK);
    CVXTEST(t, clone.head == NULL);
    CVXTEST(t, clone.count == 0);
    dll_drop(&list);
    dll_drop(&clone);

    // no vtabv, values are shallow copied and both links are set
    CVXTEST(t, dll_init(&list, NULL) == CVX_FLAG_OK);
    for (size_t i = 0; i < 4; i++)
        CVXTEST(t, dll_push(&list, list.count, cvxt_void(i * 10)) == CVX_FLAG_OK);
    CVXTEST(t, dll_clone(&list, &clone) == CVX_FLAG_OK);
    CVXTEST(t, clone.count == 4);
    CVXTEST(t, clone.head != list.head);
    CVXTEST(t, clone.head->prev == NULL);
    size_t i = 0;
    for (struct DoublyLinkedListNode *node = clone.head; node; node = node->next, i++)
    {
        CVXTEST(t, node->value == cvxt_void(i * 10));
        if (node->next)
            CVXTEST(t, node->next->prev == node);
    }
    CVXTEST(t, i == 4);
    dll_drop(&list);
    dll_drop(&clone);

    // vtabv->copy, values are deep copied
    CVXTEST(t, dll_init(&list, &dll_str_vtabv) == CVX_FLAG_OK);
    CVXTEST(t, dll_push(&list, list.count, strdup("Foo")) == CVX_FLAG_OK);
    CVXTEST(t, dll_push(&list, list.count, strdup("Bar")) == CVX_FLAG_OK);
    CVXTEST(t, dll_clone(&list, &clone) == CVX_FLAG_OK);
    CVXTEST(t, clone.vtabv == list.vtabv);
    CVXTEST(t, clone.count == 2);
    CVXTEST(t, clone.head->value != list.head->value);
    CVXTEST(t, strcmp(clone.head->value, "Foo") == 0);
    CVXTEST(t, strcmp(clone.tail->value, "Bar") == 0);
    dll_drop(&list);
    dll_drop(&clone);
}

static void singly_linked_list_clone_alloc(struct cvxt_test *t)
{
    struct SinglyLinkedList list, clone;

    // Fail on every node; already linked nodes and the copied value are freed
    for (int fail_after = 0; fail_after < 3; fail_after++)
    {
        CVXTEST(t, sll_init(&list, NULL) == CVX_FLAG_OK);
        for (size_t i = 0; i < 3; i++)
            CVXTEST(t, sll_push(&list, list.count, cvxt_void(i)) == CVX_FLAG_OK);
        CVXT_MALLOC_FAIL_AFTER(fail_after);
        CVXTEST(t, sll_clone(&list, &clone) == CVX_FLAG_ALLOC);
        CVXT_MALLOC_RESET();
        CVXTEST(t, clone.head == NULL);
        CVXTEST(t, clone.count == 0);
        sll_drop(&list);

        CVXTEST(t, sll_init(&list, &sll_str_vtabv) == CVX_FLAG_OK);
        CVXTEST(t, sll_push(&list, list.count, strdup("Foo")) == CVX_FLAG_OK);
        CVXTEST(t, sll_push(&list, list.count, strdup("Bar")) == CVX_FLAG_OK);
        CVXTEST(t, sll_push(&list, list.count, strdup("Baz")) == CVX_FLAG_OK);
        CVXT_MALLOC_FAIL_AFTER(fail_after);
        CVXTEST(t, sll_clone(&list, &clone) == CVX_FLAG_ALLOC);
        CVXT_MALLOC_RESET();
        CVXTEST(t, clone.head == NULL);
        CVXTEST(t, clone.count == 0);
        sll_drop(&list);
    }
}

static void doubly_linked_list_clone_alloc(struct cvxt_test *t)
{
    struct DoublyLinkedList list, clone;

    // Fail on every node; already linked nodes and the copied value are freed
    for (int fail_after = 0; fail_after < 3; fail_after++)
    {
        CVXTEST(t, dll_init(&list, NULL) == CVX_FLAG_OK);
        for (size_t i = 0; i < 3; i++)
            CVXTEST(t, dll_push(&list, list.count, cvxt_void(i)) == CVX_FLAG_OK);
        CVXT_MALLOC_FAIL_AFTER(fail_after);
        CVXTEST(t, dll_clone(&list, &clone) == CVX_FLAG_ALLOC);
        CVXT_MALLOC_RESET();
        CVXTEST(t, clone.head == NULL);
        CVXTEST(t, clone.count == 0);
        dll_drop(&list);

        CVXTEST(t, dll_init(&list, &dll_str_vtabv) == CVX_FLAG_OK);
        CVXTEST(t, dll_push(&list, list.count, strdup("Foo")) == CVX_FLAG_OK);
        CVXTEST(t, dll_push(&list, list.count, strdup("Bar")) == CVX_FLAG_OK);
        CVXTEST(t, dll_push(&list, list.count, strdup("Baz")) == CVX_FLAG_OK);
        CVXT_MALLOC_FAIL_AFTER(fail_after);
        CVXTEST(t, dll_clone(&list, &clone) == CVX_FLAG_ALLOC);
        CVXT_MALLOC_RESET();
        CVXTEST(t, clone.head == NULL);
        CVXTEST(t, clone.count == 0);
        dll_drop(&list);
    }
}

// clang-format off
CVXT_SUITE(cvx_linked_list_tests_layout,
    linked_list_node_layout,
)
CVXT_SUITE(cvx_linked_list_tests_drop,
    singly_linked_list_drop,
    doubly_linked_list_drop,
)
CVXT_SUITE(cvx_linked_list_tests_clone,
    singly_linked_list_clone,
    doubly_linked_list_clone,
    singly_linked_list_clone_alloc,
    doubly_linked_list_clone_alloc,
)

CVXT_MAIN(LinkedList,
    cvx_linked_list_tests_layout,
    cvx_linked_list_tests_drop,
    cvx_linked_list_tests_clone,
)
// clang-format on
