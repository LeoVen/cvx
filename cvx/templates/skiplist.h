/**
 * @file
 * @author Leonardo Vencovsky
 * @brief An ordered map or set implemented as a skiplist.
 * @version 0.0.1
 *
 * Entries are kept sorted by key, ordered by vtabk->comp. Every node is on
 * level 0, and each node also joins the level above it with probability
 * p = 1 / 2^CVX_SKIPLIST_P_SHIFT, so searches skip ahead on the upper levels
 * and drop down until they reach the key:
 *
 * ```
 * level 2:  head ---------------------------> 40
 * level 1:  head ------> 10 ----------------> 40
 * level 0:  head -> 5 -> 10 -> 20 -> 30 ----> 40
 * ```
 *
 * Node heights are random, drawn from a generator whose state lives in the
 * skiplist, so the same seed and the same operations always build the same
 * skiplist.
 *
 * A set stores keys only: every CVX_VAL parameter and function of the map is
 * left out, `_get` returns the stored key, and `_replace` takes the place of
 * `_upsert`.
 *
 * ## Complexity
 *
 * | Operation                                     | Expected     |
 * |-----------------------------------------------|--------------|
 * | insert, update, upsert, remove, get, find     | O(log n)     |
 * | front, back, iter_front, iter_back            | O(1)         |
 * | iter_next, iter_prev                          | O(1)         |
 * | iter_remove                                   | O(log n)     |
 * | clone, clear, drop                            | O(n)         |
 * | swap, steal (other than clearing self)        | O(1)         |
 *
 */

#include "cvx/fallback.h"

// clang-format off
#ifndef CVX_KEY
#error "skiplist.h requires CVX_KEY to be defined (the key type)"
#endif
#if defined(CVX_KIND_MAP) == defined(CVX_KIND_SET)
#error "skiplist.h requires exactly one of CVX_KIND_MAP or CVX_KIND_SET"
#endif
#if defined(CVX_KIND_MAP) && !defined(CVX_VAL)
#error "skiplist.h requires CVX_VAL to be defined when options.kind is \"map\" (the value type)"
#endif
#if defined(CVX_KIND_SET) && defined(CVX_VAL)
#error "skiplist.h: CVX_VAL must not be defined when options.kind is \"set\" (a set has no values)"
#endif
#ifndef CVX_SNAME
#error "skiplist.h requires CVX_SNAME to be defined (the struct name)"
#endif
#ifndef CVX_PFX
#error "skiplist.h requires CVX_PFX to be defined (the function prefix)"
#endif
// clang-format on

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "cvx/core.h"
#include "cvx/flags.h"
#include "cvx/names.h" // IWYU pragma: keep

#define FUNC(X) CVX_(CVX_PFX, NAME##X)
#define VTAB_K CVX_(CVX_SNAME, NAME##_vtabk)
#ifdef CVX_KIND_MAP
#define VTAB_V CVX_(CVX_SNAME, NAME##_vtabv)
#endif
#define NODE CVX_(CVX_SNAME, NAME##_node)
#define ITER CVX_(CVX_SNAME, NAME##_iter)

/**
 * @brief Random generator used to pick node heights.
 *
 * A function or function-like macro called as `CVX_SKIPLIST_RAND(state)`,
 * where `state` is a `uint64_t *` pointing to the skiplist's generator state.
 * It must advance `*state` and return 64 random bits as a `uint64_t`. The
 * default is a splitmix64 generator defined in skiplist.c.
 */
#ifndef CVX_SKIPLIST_RAND
#define CVX_SKIPLIST_RAND FUNC(__splitmix64)
#endif

/// Maximum height of a node, and of the head sentinel
#ifndef CVX_SKIPLIST_MAX_LEVEL
#define CVX_SKIPLIST_MAX_LEVEL 32
#endif
/// p = 1 / 2^CVX_SKIPLIST_P_SHIFT, the chance a node joins the next level up
#ifndef CVX_SKIPLIST_P_SHIFT
#define CVX_SKIPLIST_P_SHIFT 1
#endif

// clang-format off
#if CVX_SKIPLIST_MAX_LEVEL < 1
#error "skiplist.h: CVX_SKIPLIST_MAX_LEVEL must be greater than or equal to 1"
#endif
#if CVX_SKIPLIST_P_SHIFT < 1
#error "skiplist.h: CVX_SKIPLIST_P_SHIFT must be greater than or equal to 1"
#endif
#if (CVX_SKIPLIST_MAX_LEVEL - 1) * CVX_SKIPLIST_P_SHIFT > 64
#error "skiplist.h: (CVX_SKIPLIST_MAX_LEVEL - 1) * CVX_SKIPLIST_P_SHIFT must be at most 64, the bits of one random value"
#endif
// clang-format on

/**
 * @brief Virtual table of callbacks used to manage CVX_KEY keys.
 *
 * @note comp is required and checked by `_init`. copy and drop are optional.
 *
 * @note When `copy` is NULL, keys are shallow-copied instead.
 * @note When `drop` is NULL, keys are released without any extra cleanup.
 */
struct VTAB_K
{
    CVX_VTAB_COMP(comp, CVX_KEY); //!< Ordering of two keys; required
    CVX_VTAB_COPY(copy, CVX_KEY); //!< Deep-copies one key
    CVX_VTAB_DROP(drop, CVX_KEY); //!< Releases resources owned by one key
};

#ifdef CVX_KIND_MAP
/**
 * @brief Virtual table of optional callbacks used to manage CVX_VAL values.
 *
 * @note Only present when options.kind is "map".
 *
 * @note When `copy` is NULL, values are shallow-copied instead.
 * @note When `drop` is NULL, values are released without any extra cleanup.
 */
struct VTAB_V
{
    CVX_VTAB_COPY(copy, CVX_VAL); //!< Deep-copies one value
    CVX_VTAB_DROP(drop, CVX_VAL); //!< Releases resources owned by one value
};
#endif

/**
 * @brief One entry of the skiplist.
 */
struct NODE
{
    CVX_KEY key; //!< Stored key
#ifdef CVX_KIND_MAP
    CVX_VAL val; //!< Stored value; only present when options.kind is "map"
#endif
    size_t height;       //!< Number of levels this node is on, the length of next
    struct NODE *prev;   //!< Previous node on level 0, or NULL for the first node
    struct NODE *next[]; //!< Next node on each level, or NULL for the last one
};

/**
 * @brief A skiplist container.
 */
struct CVX_SNAME
{
    size_t count;         //!< Number of stored entries
    size_t level;         //!< Number of levels in use, at most CVX_SKIPLIST_MAX_LEVEL
    struct VTAB_K *vtabk; //!< Virtual table for CVX_KEY; comp is required
#ifdef CVX_KIND_MAP
    struct VTAB_V *vtabv; //!< Virtual table for CVX_VAL, may be NULL; map only
#endif
    struct NODE *head; //!< Sentinel node; head->next[i] is the first node on level i
    struct NODE *tail; //!< Last node, or NULL when empty
    uint64_t rng;      //!< State of CVX_SKIPLIST_RAND
};

/**
 * @brief A skiplist bidirectional iterator.
 */
struct ITER
{
    struct CVX_SNAME *map; //!< Skiplist this iterator walks
    struct NODE *node;     //!< Current entry, or NULL when ended
};

#ifdef CVX_KIND_MAP
/**
 * @brief Initializes self as an empty skiplist.
 *
 * @param self a non-NULL pointer to an uninitialized skiplist
 * @param vtabk the vtable for keys; comp is required, copy and drop are optional
 * @param vtabv the vtable for values, may be NULL
 * @param seed the initial state of the generator picking node heights
 *
 * @note vtabk and vtabv must outlive self and every clone of it, and must not
 * be modified afterwards. This is why no other function returns CVX_FLAG_VTAB.
 *
 * Error Handling
 * - CVX_FLAG_VTAB: if vtabk or vtabk->comp is NULL
 * - CVX_FLAG_ALLOC: if allocating the head sentinel fails
 **/
enum cvx_flags FUNC(_init)(struct CVX_SNAME *self, struct VTAB_K *vtabk, struct VTAB_V *vtabv,
                           uint64_t seed);
#else
/**
 * @brief Initializes self as an empty skiplist.
 *
 * @param self a non-NULL pointer to an uninitialized skiplist
 * @param vtabk the vtable for keys; comp is required, copy and drop are optional
 * @param seed the initial state of the generator picking node heights
 *
 * @note vtabk must outlive self and every clone of it, and must not be
 * modified afterwards. This is why no other function returns CVX_FLAG_VTAB.
 *
 * Error Handling
 * - CVX_FLAG_VTAB: if vtabk or vtabk->comp is NULL
 * - CVX_FLAG_ALLOC: if allocating the head sentinel fails
 **/
enum cvx_flags FUNC(_init)(struct CVX_SNAME *self, struct VTAB_K *vtabk, uint64_t seed);
#endif
/**
 * @brief Frees every node and the head sentinel, dropping every key and value.
 *
 * @param self a pointer to an initialized skiplist; NULL is accepted and ignored
 *
 * @note self must be initialized again before reuse. To empty it and keep
 * using it, call `_clear` instead.
 **/
void FUNC(_drop)(struct CVX_SNAME *self);
/**
 * @brief Initializes clone as a deep copy of self.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param clone a non-NULL pointer to an uninitialized skiplist
 *
 * @note Keys and values are copied with vtabk->copy and vtabv->copy if set,
 * otherwise shallow-copied. Every node keeps its height, so clone has the same
 * shape as self, and the generator state is copied too. clone shares self's
 * vtables.
 *
 * Error Handling
 * - CVX_FLAG_ALLOC: if allocating a node fails; clone is left dropped
 * - any flag returned by vtabk->copy or vtabv->copy; clone is left dropped
 **/
enum cvx_flags FUNC(_clone)(struct CVX_SNAME *self, struct CVX_SNAME *clone);
/**
 * @brief Removes every entry, dropping every key and value.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 *
 * @note self stays initialized, with the same vtables and generator state.
 **/
void FUNC(_clear)(struct CVX_SNAME *self);
/**
 * @brief Exchanges the contents of self and other, in O(1).
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param other a non-NULL pointer to an initialized skiplist
 *
 * @note Every field is exchanged, including the vtables and generator states.
 * Iterators keep pointing to the skiplist they were created from, so they
 * become invalid.
 **/
void FUNC(_swap)(struct CVX_SNAME *self, struct CVX_SNAME *other);
/**
 * @brief Moves every entry of other into self, replacing self's entries.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param other a non-NULL pointer to an initialized skiplist
 *
 * @note Equivalent to `_clear(self)` followed by `_swap(self, other)`: no
 * entry is copied, and nothing is allocated. Afterwards self has other's
 * entries and vtables, and other is empty with self's former vtables.
 **/
void FUNC(_steal)(struct CVX_SNAME *self, struct CVX_SNAME *other);
/**
 * @brief True if count is 0.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 *
 * @return self->count == 0
 **/
bool FUNC(_empty)(struct CVX_SNAME *self);
/**
 * @brief Number of entries currently stored.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 *
 * @return the value of self->count
 **/
size_t FUNC(_count)(struct CVX_SNAME *self);
#ifdef CVX_KIND_MAP
/**
 * @brief Inserts a new entry, taking ownership of key and val.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param key the key to insert
 * @param val the value to associate with key
 *
 * @note On failure, key and val still belong to the caller.
 *
 * Error Handling
 * - CVX_FLAG_DUPLICATE: if key is already present
 * - CVX_FLAG_ALLOC: if allocating the node fails
 **/
enum cvx_flags FUNC(_insert)(struct CVX_SNAME *self, CVX_KEY key, CVX_VAL val);
/**
 * @brief Replaces the value of an existing key, taking ownership of val.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param key the key to look up; it is only borrowed
 * @param val the new value
 * @param old_val out parameter for the value previously stored
 *
 * @note If `old_val` is NULL, the old value is dropped (vtabv->drop, if set).
 * Otherwise ownership of it moves to the caller.
 *
 * Error Handling
 * - CVX_FLAG_NOT_FOUND: if key is not present; val still belongs to the caller
 **/
enum cvx_flags FUNC(_update)(struct CVX_SNAME *self, CVX_KEY key, CVX_VAL val, CVX_VAL *old_val);
/**
 * @brief Replaces the value of key, or inserts a new entry if key is absent,
 * taking ownership of key and val.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param key the key to insert or look up
 * @param val the value to associate with key
 * @param old_val out parameter for the value previously stored, if any
 *
 * @note If key is present, the stored key is kept and the passed key is
 * dropped (vtabk->drop, if set). If `old_val` is NULL, the old value is
 * dropped (vtabv->drop, if set). Otherwise ownership of it moves to the
 * caller. `old_val` is not written when key is inserted.
 *
 * Error Handling
 * - CVX_FLAG_ALLOC: if key is absent and allocating the node fails; key and
 * val still belong to the caller
 **/
enum cvx_flags FUNC(_upsert)(struct CVX_SNAME *self, CVX_KEY key, CVX_VAL val, CVX_VAL *old_val);
/**
 * @brief Inserts a new entry holding copies of key and val.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param key the key to copy; it is only borrowed
 * @param val the value to copy; it is only borrowed
 *
 * @note Copies are made with vtabk->copy and vtabv->copy if set, otherwise
 * shallow. Nothing is copied when key is already present.
 *
 * Error Handling
 * - CVX_FLAG_DUPLICATE: if key is already present
 * - CVX_FLAG_ALLOC: if allocating the node fails
 * - any flag returned by vtabk->copy or vtabv->copy
 **/
enum cvx_flags FUNC(_insert_copy)(struct CVX_SNAME *self, CVX_KEY key, CVX_VAL val);
/**
 * @brief Replaces the value of an existing key with a copy of val.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param key the key to look up; it is only borrowed
 * @param val the value to copy; it is only borrowed
 * @param old_val out parameter for the value previously stored
 *
 * @note If `old_val` is NULL, the old value is dropped (vtabv->drop, if set).
 * Otherwise ownership of it moves to the caller.
 *
 * Error Handling
 * - CVX_FLAG_NOT_FOUND: if key is not present
 * - any flag returned by vtabv->copy; the stored value is unchanged
 **/
enum cvx_flags FUNC(_update_copy)(struct CVX_SNAME *self, CVX_KEY key, CVX_VAL val,
                                  CVX_VAL *old_val);
/**
 * @brief Replaces the value of key with a copy of val, or inserts copies of
 * key and val if key is absent.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param key the key to look up, and copy if absent; it is only borrowed
 * @param val the value to copy; it is only borrowed
 * @param old_val out parameter for the value previously stored, if any
 *
 * @note key is copied only when it is inserted. If `old_val` is NULL, the old
 * value is dropped (vtabv->drop, if set). Otherwise ownership of it moves to
 * the caller. `old_val` is not written when key is inserted.
 *
 * Error Handling
 * - CVX_FLAG_ALLOC: if key is absent and allocating the node fails
 * - any flag returned by vtabk->copy or vtabv->copy; the skiplist is unchanged
 **/
enum cvx_flags FUNC(_upsert_copy)(struct CVX_SNAME *self, CVX_KEY key, CVX_VAL val,
                                  CVX_VAL *old_val);
/**
 * @brief Removes the entry of key, returning its stored key and value.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param key the key to look up; it is only borrowed
 * @param out_key out parameter for the stored key
 * @param out_val out parameter for the stored value
 *
 * @note If `out_key` or `out_val` is NULL, that part of the entry is dropped
 * (vtabk->drop or vtabv->drop, if set). Otherwise ownership of it moves to the
 * caller.
 *
 * Error Handling
 * - CVX_FLAG_NOT_FOUND: if key is not present
 **/
enum cvx_flags FUNC(_remove)(struct CVX_SNAME *self, CVX_KEY key, CVX_KEY *out_key,
                             CVX_VAL *out_val);
/**
 * @brief Gets the value of key.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param key the key to look up; it is only borrowed
 * @param out out parameter for a shallow copy of the value
 *
 * @note If `out` is NULL, the value is not set and ignored. The value written
 * to `out` still belongs to the skiplist, and is valid until key is removed.
 *
 * Error Handling
 * - CVX_FLAG_NOT_FOUND: if key is not present
 **/
enum cvx_flags FUNC(_get)(struct CVX_SNAME *self, CVX_KEY key, CVX_VAL *out);
/**
 * @brief Gets a pointer to the value of key, to read or modify it in place.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param key the key to look up; it is only borrowed
 * @param out out parameter for a pointer to the stored value
 *
 * @note If `out` is NULL, the value is not set and ignored. Nodes never move,
 * so the pointer is valid until key is removed.
 *
 * Error Handling
 * - CVX_FLAG_NOT_FOUND: if key is not present
 **/
enum cvx_flags FUNC(_get_ref)(struct CVX_SNAME *self, CVX_KEY key, CVX_VAL **out);
/**
 * @brief Gets the entry with the smallest key.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param out_key out parameter for a shallow copy of the first key
 * @param out_val out parameter for a shallow copy of the first value
 *
 * @note If `out_key` or `out_val` is NULL, it is not set and ignored. Both
 * still belong to the skiplist.
 *
 * Error Handling
 * - CVX_FLAG_EMPTY: if the skiplist is empty
 **/
enum cvx_flags FUNC(_front)(struct CVX_SNAME *self, CVX_KEY *out_key, CVX_VAL *out_val);
/**
 * @brief Gets the entry with the largest key.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param out_key out parameter for a shallow copy of the last key
 * @param out_val out parameter for a shallow copy of the last value
 *
 * @note If `out_key` or `out_val` is NULL, it is not set and ignored. Both
 * still belong to the skiplist.
 *
 * Error Handling
 * - CVX_FLAG_EMPTY: if the skiplist is empty
 **/
enum cvx_flags FUNC(_back)(struct CVX_SNAME *self, CVX_KEY *out_key, CVX_VAL *out_val);
#else
/**
 * @brief Inserts key, taking ownership of it.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param key the key to insert
 *
 * @note On failure, key still belongs to the caller.
 *
 * Error Handling
 * - CVX_FLAG_DUPLICATE: if key is already present
 * - CVX_FLAG_ALLOC: if allocating the node fails
 **/
enum cvx_flags FUNC(_insert)(struct CVX_SNAME *self, CVX_KEY key);
/**
 * @brief Inserts key, or swaps it in for the equal stored key, taking
 * ownership of key.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param key the key to insert or swap in
 * @param old_key out parameter for the key previously stored, if any
 *
 * @note If an equal key is stored, it is replaced by key and moves to the
 * caller through `old_key`, or is dropped (vtabk->drop, if set) when `old_key`
 * is NULL. Iterators stay valid, but shallow copies of the old key, such as
 * one returned by `_get`, do not. `old_key` is not written when key is
 * inserted.
 *
 * Error Handling
 * - CVX_FLAG_ALLOC: if key is absent and allocating the node fails; key still
 * belongs to the caller
 **/
enum cvx_flags FUNC(_replace)(struct CVX_SNAME *self, CVX_KEY key, CVX_KEY *old_key);
/**
 * @brief Inserts a copy of key.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param key the key to copy; it is only borrowed
 *
 * @note The copy is made with vtabk->copy if set, otherwise shallow. Nothing
 * is copied when key is already present.
 *
 * Error Handling
 * - CVX_FLAG_DUPLICATE: if key is already present
 * - CVX_FLAG_ALLOC: if allocating the node fails
 * - any flag returned by vtabk->copy
 **/
enum cvx_flags FUNC(_insert_copy)(struct CVX_SNAME *self, CVX_KEY key);
/**
 * @brief Inserts a copy of key, or swaps a copy in for the equal stored key.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param key the key to copy; it is only borrowed
 * @param old_key out parameter for the key previously stored, if any
 *
 * @note Like `_replace`, but stores a copy made with vtabk->copy if set,
 * otherwise shallow.
 *
 * Error Handling
 * - CVX_FLAG_ALLOC: if key is absent and allocating the node fails
 * - any flag returned by vtabk->copy; the skiplist is unchanged
 **/
enum cvx_flags FUNC(_replace_copy)(struct CVX_SNAME *self, CVX_KEY key, CVX_KEY *old_key);
/**
 * @brief Removes key, returning the stored key.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param key the key to look up; it is only borrowed
 * @param out_key out parameter for the stored key
 *
 * @note If `out_key` is NULL, the stored key is dropped (vtabk->drop, if set).
 * Otherwise ownership of it moves to the caller.
 *
 * Error Handling
 * - CVX_FLAG_NOT_FOUND: if key is not present
 **/
enum cvx_flags FUNC(_remove)(struct CVX_SNAME *self, CVX_KEY key, CVX_KEY *out_key);
/**
 * @brief Gets the stored key equal to key.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param key the key to look up; it is only borrowed
 * @param out out parameter for a shallow copy of the stored key
 *
 * @note The stored key may be a different object than key, for example
 * another pointer to an equal string, which makes this useful for interning.
 * If `out` is NULL, the value is not set and ignored. The key written to `out`
 * still belongs to the skiplist, and is valid until it is removed or replaced.
 *
 * Error Handling
 * - CVX_FLAG_NOT_FOUND: if key is not present
 **/
enum cvx_flags FUNC(_get)(struct CVX_SNAME *self, CVX_KEY key, CVX_KEY *out);
/**
 * @brief Gets the smallest key.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param out_key out parameter for a shallow copy of the first key
 *
 * @note If `out_key` is NULL, it is not set and ignored. The key still belongs
 * to the skiplist.
 *
 * Error Handling
 * - CVX_FLAG_EMPTY: if the skiplist is empty
 **/
enum cvx_flags FUNC(_front)(struct CVX_SNAME *self, CVX_KEY *out_key);
/**
 * @brief Gets the largest key.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param out_key out parameter for a shallow copy of the last key
 *
 * @note If `out_key` is NULL, it is not set and ignored. The key still belongs
 * to the skiplist.
 *
 * Error Handling
 * - CVX_FLAG_EMPTY: if the skiplist is empty
 **/
enum cvx_flags FUNC(_back)(struct CVX_SNAME *self, CVX_KEY *out_key);
#endif
/**
 * @brief True if key is present.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param key the key to look up; it is only borrowed
 *
 * @return true if an entry compares equal to key
 **/
bool FUNC(_contains)(struct CVX_SNAME *self, CVX_KEY key);
/**
 * @brief Creates an iterator at the entry of key.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param key the key to look up; it is only borrowed
 * @param out out parameter for an iterator at the entry of key
 *
 * @note If `out` is NULL, the value is not set and ignored. `out` is not
 * written when key is not present.
 *
 * Error Handling
 * - CVX_FLAG_NOT_FOUND: if key is not present
 **/
enum cvx_flags FUNC(_find)(struct CVX_SNAME *self, CVX_KEY key, struct ITER *out);
/**
 * @brief Creates an iterator at the first entry whose key is not less than key.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param key the key to look up; it is only borrowed
 * @param out out parameter for an iterator at the first entry >= key
 *
 * @note Unlike other functions, `out` is written on CVX_FLAG_NOT_FOUND too:
 * - CVX_FLAG_OK: out is at the entry equal to key; the first entry greater
 * than key is the next one
 * - CVX_FLAG_NOT_FOUND and out not ended: out is at the first entry greater
 * than key, where key would be inserted before
 * - CVX_FLAG_NOT_FOUND and out ended: every key is less than key
 *
 * @note If `out` is NULL, the value is not set and ignored.
 *
 * Error Handling
 * - CVX_FLAG_NOT_FOUND: if key is not present
 **/
enum cvx_flags FUNC(_lower_bound)(struct CVX_SNAME *self, CVX_KEY key, struct ITER *out);
/**
 * @brief Creates an iterator at the entry with the smallest key.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param out a non-NULL out parameter for the iterator
 *
 * @note On an empty skiplist, out is ended, so loops stop right away.
 *
 * @return true if out is at an entry, false if the skiplist is empty
 **/
bool FUNC(_iter_front)(struct CVX_SNAME *self, struct ITER *out);
/**
 * @brief Creates an iterator at the entry with the largest key.
 *
 * @param self a non-NULL pointer to an initialized skiplist
 * @param out a non-NULL out parameter for the iterator
 *
 * @note On an empty skiplist, out is ended, so loops stop right away.
 *
 * @return true if out is at an entry, false if the skiplist is empty
 **/
bool FUNC(_iter_back)(struct CVX_SNAME *self, struct ITER *out);
/**
 * @brief Moves it to the entry with the next larger key.
 *
 * @param it a non-NULL pointer to a valid iterator
 *
 * @note Moving past the last entry leaves it ended. Calling it on an ended
 * iterator does nothing.
 *
 * @return true if it is now at an entry, false if it is ended
 **/
bool FUNC(_iter_next)(struct ITER *it);
/**
 * @brief Moves it to the entry with the next smaller key.
 *
 * @param it a non-NULL pointer to a valid iterator
 *
 * @note Moving past the first entry leaves it ended. Calling it on an ended
 * iterator does nothing.
 *
 * @return true if it is now at an entry, false if it is ended
 **/
bool FUNC(_iter_prev)(struct ITER *it);
/**
 * @brief Key of the current entry.
 *
 * @param it a non-NULL pointer to a valid iterator
 *
 * @return a pointer to the stored key, or NULL if it is ended. The key must
 * not be modified.
 **/
CVX_KEY const *FUNC(_iter_key)(struct ITER *it);
#ifdef CVX_KIND_MAP
/**
 * @brief Value of the current entry, to read or modify it in place.
 *
 * @param it a non-NULL pointer to a valid iterator
 *
 * @return a pointer to the stored value, or NULL if it is ended
 **/
CVX_VAL *FUNC(_iter_val)(struct ITER *it);
/**
 * @brief Removes the current entry and moves it to the entry after it.
 *
 * @param it a non-NULL pointer to a valid iterator
 * @param out_key out parameter for the stored key
 * @param out_val out parameter for the stored value
 *
 * @note it stays valid: it is at the next entry, or ended if the removed entry
 * was the last. Every other iterator of the same skiplist becomes invalid. If
 * `out_key` or `out_val` is NULL, that part of the entry is dropped
 * (vtabk->drop or vtabv->drop, if set). Otherwise ownership of it moves to the
 * caller.
 *
 * Error Handling
 * - CVX_FLAG_RANGE: if it is ended
 **/
enum cvx_flags FUNC(_iter_remove)(struct ITER *it, CVX_KEY *out_key, CVX_VAL *out_val);
#else
/**
 * @brief Removes the current key and moves it to the key after it.
 *
 * @param it a non-NULL pointer to a valid iterator
 * @param out_key out parameter for the stored key
 *
 * @note it stays valid: it is at the next key, or ended if the removed key was
 * the last. Every other iterator of the same skiplist becomes invalid. If
 * `out_key` is NULL, the stored key is dropped (vtabk->drop, if set).
 * Otherwise ownership of it moves to the caller.
 *
 * Error Handling
 * - CVX_FLAG_RANGE: if it is ended
 **/
enum cvx_flags FUNC(_iter_remove)(struct ITER *it, CVX_KEY *out_key);
#endif
