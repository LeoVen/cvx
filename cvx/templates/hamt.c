#include "hamt.h"

// Not part of the public API.
// clang-format off
static enum cvx_flags FUNC(__insert)(struct CVX_SNAME *self, CVX_KEY key, CVX_VAL val, bool replace, CVX_VAL *old_val);
static enum cvx_flags FUNC(__make_subtree)(struct NODE *leaf1, struct NODE *leaf2, size_t depth, struct NODE **out);
static enum cvx_flags FUNC(__make_node_internal)(size_t size, CVX_HAMT_BITMAP_T bitmap, struct NODE **out);
static enum cvx_flags FUNC(__make_node_leaf)(CVX_KEY key, CVX_VAL val, CVX_HAMT_HASH_T hash, struct NODE **out);
static enum cvx_flags FUNC(__make_entry)(CVX_KEY key, CVX_VAL val, CVX_HAMT_HASH_T hash, struct ENTRY **out);
static struct ENTRY * FUNC(__has_duplicate_chained)(struct CVX_SNAME *self, CVX_KEY *key, struct ENTRY *entry);
static void FUNC(__drop_node)(struct CVX_SNAME *self, struct NODE **root);
static void FUNC(__drop_node_leaf)(struct CVX_SNAME *self, struct NODE **leaf);
static void FUNC(__drop_entry)(struct CVX_SNAME *self, struct ENTRY **entry);
// clang-format on

enum cvx_flags FUNC(_init)(struct CVX_SNAME *self, struct VTAB_K *vtabk, struct VTAB_V *vtabv)
{
    *self = (struct CVX_SNAME){ 0 };

    if (!vtabk || !vtabk->hash || !vtabk->comp)
        return CVX_FLAG_VTAB;

    self->vtabk = vtabk;
    self->vtabv = vtabv;

    return CVX_FLAG_OK;
}

void FUNC(_drop)(struct CVX_SNAME *self)
{
    if (!self)
        return;

    FUNC(__drop_node)(self, &self->root);
    self->count = 0;
}

enum cvx_flags FUNC(_clone)(struct CVX_SNAME *orig, struct CVX_SNAME *clone)
{
    // TODO:
    // This is going to be tricky. If allocation fails mid-cloning, I'll have to
    // cleanup the tree and hope that it isn't in some intermediate state.
    return CVX_FLAG_OK;
}

enum cvx_flags FUNC(_insert)(struct CVX_SNAME *self, CVX_KEY key, CVX_VAL val)
{
    return FUNC(__insert)(self, key, val, false, NULL);
}

enum cvx_flags FUNC(_upsert)(struct CVX_SNAME *self, CVX_KEY key, CVX_VAL val, CVX_VAL *old_val)
{
    return FUNC(__insert)(self, key, val, true, old_val);
}

enum cvx_flags FUNC(_remove)(struct CVX_SNAME *self, CVX_KEY key, CVX_VAL *out)
{
    if (!self->vtabk || !self->vtabk->hash || !self->vtabk->comp)
        return CVX_FLAG_VTAB;

    if (FUNC(_empty)(self))
        return CVX_FLAG_NOT_FOUND;

    CVX_HAMT_HASH_T hash = (CVX_HAMT_HASH_T)self->vtabk->hash(&key);

    struct NODE **slots[CVX_HAMT_DEPTH];
    slots[0] = &self->root;

    size_t depth = 0;
    while ((*slots[depth])->type == CVX_HAMT_NODE_INTERNAL)
    {
        struct INTERNAL *node = &(*slots[depth])->as.internal;

        size_t chunk = (hash >> (depth * CVX_HAMT_CHUNK_BITS)) & CVX_HAMT_CHUNK_MASK;
        CVX_HAMT_BITMAP_T mask = (CVX_HAMT_BITMAP_T)1 << chunk;

        if ((node->bitmap & mask) == 0)
            return CVX_FLAG_NOT_FOUND;

        size_t index = cvx_popcount(node->bitmap & (mask - 1));

        slots[depth + 1] = &node->children[index];
        depth++;
    }

    struct NODE *leaf = *slots[depth];
    struct ENTRY *prev = NULL;
    struct ENTRY *entry = &leaf->as.leaf;

    if (entry->hash != hash)
        return CVX_FLAG_NOT_FOUND;

    while (entry && self->vtabk->comp(&key, &entry->key) != 0)
    {
        prev = entry;
        entry = entry->next;
    }

    if (!entry)
        return CVX_FLAG_NOT_FOUND;

    if (out)
        *out = entry->val;
    else if (self->vtabv && self->vtabv->drop)
        self->vtabv->drop(&entry->val);

    if (self->vtabk->drop)
        self->vtabk->drop(&entry->key);

    if (prev)
    {
        prev->next = entry->next;
        cvx_free(entry);
    }
    else if (entry->next)
    {
        // The head entry lives inside the leaf node, so pull the next one into it
        struct ENTRY *next = entry->next;
        *entry = *next;
        cvx_free(next);
    }
    else
    {
        cvx_free(leaf);
        *slots[depth] = NULL;

        for (size_t d = depth; d > 0;)
        {
            d--;

            struct NODE *parent = *slots[d];
            struct INTERNAL *node = &parent->as.internal;
            size_t count = cvx_popcount(node->bitmap);

            if (!*slots[d + 1])
            {
                size_t chunk = (hash >> (d * CVX_HAMT_CHUNK_BITS)) & CVX_HAMT_CHUNK_MASK;
                CVX_HAMT_BITMAP_T mask = (CVX_HAMT_BITMAP_T)1 << chunk;
                size_t index = cvx_popcount(node->bitmap & (mask - 1));

                memmove(&node->children[index], &node->children[index + 1],
                        (count - index - 1) * sizeof(struct NODE *));
                node->bitmap &= ~mask;
                count--;
            }

            if (count > 1 || (count == 1 && node->children[0]->type == CVX_HAMT_NODE_INTERNAL))
                break;

            *slots[d] = count == 1 ? node->children[0] : NULL;
            cvx_free(node->children);
            cvx_free(parent);
        }
    }

    self->count--;
    return CVX_FLAG_OK;
}

enum cvx_flags FUNC(_get)(struct CVX_SNAME *self, CVX_KEY key, CVX_VAL *out)
{
    if (!self->vtabk || !self->vtabk->hash || !self->vtabk->comp)
        return CVX_FLAG_VTAB;

    if (FUNC(_empty)(self))
        return CVX_FLAG_NOT_FOUND;

    struct NODE *probe = self->root;

    CVX_HAMT_HASH_T hash = (CVX_HAMT_HASH_T)self->vtabk->hash(&key);

    for (size_t depth = 0; depth < CVX_HAMT_DEPTH; depth++)
    {
        if (probe->type == CVX_HAMT_NODE_LEAF)
        {
            struct ENTRY *entry_probe = &probe->as.leaf;

            if (entry_probe->hash != hash)
                return CVX_FLAG_NOT_FOUND;

            while (entry_probe)
            {
                if (self->vtabk->comp(&key, &entry_probe->key) == 0)
                {
                    if (out)
                        *out = entry_probe->val;

                    return CVX_FLAG_OK;
                }
                entry_probe = entry_probe->next;
            }

            return CVX_FLAG_NOT_FOUND;
        }

        if (probe->type == CVX_HAMT_NODE_INTERNAL)
        {
            CVX_HAMT_BITMAP_T bitmap = probe->as.internal.bitmap;

            size_t chunk = (hash >> (depth * CVX_HAMT_CHUNK_BITS)) & CVX_HAMT_CHUNK_MASK;
            CVX_HAMT_BITMAP_T mask = (CVX_HAMT_BITMAP_T)1 << chunk;

            if ((bitmap & mask) == 0)
                return CVX_FLAG_NOT_FOUND;

            size_t index = cvx_popcount(bitmap & (mask - 1));

            probe = probe->as.internal.children[index];
        }
    }

    return CVX_FLAG_NOT_FOUND;
}

bool FUNC(_empty)(struct CVX_SNAME *self)
{
    return self->count == 0 || !self->root;
}

enum cvx_flags FUNC(__insert)(struct CVX_SNAME *self, CVX_KEY key, CVX_VAL val, bool replace,
                              CVX_VAL *old_val)
{
    if (!self->vtabk || !self->vtabk->hash || !self->vtabk->comp)
        return CVX_FLAG_VTAB;

    enum cvx_flags flag = CVX_FLAG_OK;
    struct NODE **slot = &self->root;
    struct NODE *probe = *slot;

    CVX_HAMT_HASH_T hash = (CVX_HAMT_HASH_T)self->vtabk->hash(&key);

    if (!probe)
    {
        flag = FUNC(__make_node_leaf)(key, val, hash, slot);
        if (flag != CVX_FLAG_OK)
            return flag;

        self->count++;
        return CVX_FLAG_OK;
    }

    for (size_t depth = 0; depth < CVX_HAMT_DEPTH; depth++)
    {
        if (probe->type == CVX_HAMT_NODE_LEAF)
        {
            if (probe->as.leaf.hash != hash)
            {
                // Split
                struct NODE *leaf1 = probe;
                struct NODE *leaf2;
                flag = FUNC(__make_node_leaf)(key, val, hash, &leaf2);
                if (flag != CVX_FLAG_OK)
                    return flag;

                flag = FUNC(__make_subtree)(leaf1, leaf2, depth, slot);
                if (flag != CVX_FLAG_OK)
                {
                    cvx_free(leaf2);
                    return flag;
                }
                break;
            }
            else
            {
                struct ENTRY *duplicate =
                    FUNC(__has_duplicate_chained)(self, &key, &probe->as.leaf);
                if (duplicate)
                {
                    if (!replace)
                        return CVX_FLAG_DUPLICATE;
                    if (old_val)
                        *old_val = duplicate->val;
                    else if (self->vtabv && self->vtabv->drop)
                        self->vtabv->drop(&duplicate->val);

                    if (self->vtabk && self->vtabk->drop)
                        self->vtabk->drop(&key);

                    duplicate->val = val;
                    return CVX_FLAG_OK;
                }
                else
                {
                    // Early chain on exact match
                    struct ENTRY *entry;
                    flag = FUNC(__make_entry)(key, val, hash, &entry);
                    if (flag != CVX_FLAG_OK)
                        return flag;

                    struct ENTRY *entry_probe = &probe->as.leaf;
                    while (entry_probe->next != NULL)
                        entry_probe = entry_probe->next;

                    entry_probe->next = entry;
                    break;
                }
            }
        }

        if (probe->type == CVX_HAMT_NODE_INTERNAL)
        {
            CVX_HAMT_BITMAP_T bitmap = probe->as.internal.bitmap;

            size_t chunk = (hash >> (depth * CVX_HAMT_CHUNK_BITS)) & CVX_HAMT_CHUNK_MASK;
            CVX_HAMT_BITMAP_T mask = (CVX_HAMT_BITMAP_T)1 << chunk;

            size_t old_count = cvx_popcount(bitmap);
            size_t index = cvx_popcount(bitmap & (mask - 1));

            if ((bitmap & mask) == 0)
            {
                struct NODE *new_leaf;
                flag = FUNC(__make_node_leaf)(key, val, hash, &new_leaf);
                if (flag != CVX_FLAG_OK)
                    return flag;

                struct NODE **new_children = cvx_realloc(probe->as.internal.children,
                                                         (old_count + 1) * sizeof(struct NODE *));
                if (new_children == NULL)
                {
                    cvx_free(new_leaf);
                    return CVX_FLAG_ALLOC;
                }

                memmove(&new_children[index + 1], &new_children[index],
                        (old_count - index) * sizeof(struct NODE *));
                new_children[index] = new_leaf;
                probe->as.internal.children = new_children;
                probe->as.internal.bitmap |= mask;

                break;
            }
            else
            {
                slot = &probe->as.internal.children[index];
                probe = *slot;
            }
        }
    }

    self->count++;
    return CVX_FLAG_OK;
}

enum cvx_flags FUNC(__make_subtree)(struct NODE *leaf1, struct NODE *leaf2, size_t depth,
                                    struct NODE **out)
{
    enum cvx_flags flag = CVX_FLAG_OK;
    CVX_HAMT_HASH_T hash1 = leaf1->as.leaf.hash;
    CVX_HAMT_HASH_T hash2 = leaf2->as.leaf.hash;

    uint32_t chunk1 = (hash1 >> (depth * CVX_HAMT_CHUNK_BITS)) & CVX_HAMT_CHUNK_MASK;
    uint32_t chunk2 = (hash2 >> (depth * CVX_HAMT_CHUNK_BITS)) & CVX_HAMT_CHUNK_MASK;

    CVX_HAMT_BITMAP_T mask1 = (CVX_HAMT_BITMAP_T)1 << chunk1;
    CVX_HAMT_BITMAP_T mask2 = (CVX_HAMT_BITMAP_T)1 << chunk2;

    if (chunk1 != chunk2)
    {
        struct NODE *parent;
        flag = FUNC(__make_node_internal)(2, mask1 | mask2, &parent);
        if (flag != CVX_FLAG_OK)
            return flag;

        if (chunk1 < chunk2)
        {
            parent->as.internal.children[0] = leaf1;
            parent->as.internal.children[1] = leaf2;
        }
        else
        {
            parent->as.internal.children[0] = leaf2;
            parent->as.internal.children[1] = leaf1;
        }

        *out = parent;
    }
    else
    {
        struct NODE *parent;
        flag = FUNC(__make_node_internal)(1, mask1, &parent);
        if (flag != CVX_FLAG_OK)
            return flag;

        struct NODE *subtree;
        flag = FUNC(__make_subtree)(leaf1, leaf2, depth + 1, &subtree);
        if (flag != CVX_FLAG_OK)
        {
            cvx_free(parent->as.internal.children);
            cvx_free(parent);
            return flag;
        }

        parent->as.internal.children[0] = subtree;

        *out = parent;
    }

    return CVX_FLAG_OK;
}

enum cvx_flags FUNC(__make_node_internal)(size_t size, CVX_HAMT_BITMAP_T bitmap, struct NODE **out)
{
    struct NODE *result = cvx_malloc(sizeof(struct NODE));
    if (!result)
        return CVX_FLAG_ALLOC;

    result->type = CVX_HAMT_NODE_INTERNAL;
    result->as.internal.bitmap = bitmap;

    if (size > 0)
    {
        struct NODE **children = cvx_malloc(sizeof(struct NODE *) * size);
        if (!children)
        {
            cvx_free(result);
            return CVX_FLAG_ALLOC;
        }

        result->as.internal.children = children;
    }
    else
        result->as.internal.children = NULL;

    *out = result;
    return CVX_FLAG_OK;
}

enum cvx_flags FUNC(__make_node_leaf)(CVX_KEY key, CVX_VAL val, CVX_HAMT_HASH_T hash,
                                      struct NODE **out)
{
    struct NODE *result = cvx_malloc(sizeof(struct NODE));
    if (!result)
        return CVX_FLAG_ALLOC;

    result->type = CVX_HAMT_NODE_LEAF;
    result->as.leaf.key = key;
    result->as.leaf.val = val;
    result->as.leaf.hash = hash;
    result->as.leaf.next = NULL;

    *out = result;
    return CVX_FLAG_OK;
}

enum cvx_flags FUNC(__make_entry)(CVX_KEY key, CVX_VAL val, CVX_HAMT_HASH_T hash,
                                  struct ENTRY **out)
{
    struct ENTRY *result = cvx_malloc(sizeof(struct ENTRY));
    if (!result)
        return CVX_FLAG_ALLOC;

    result->hash = hash;
    result->key = key;
    result->val = val;
    result->next = NULL;

    *out = result;
    return CVX_FLAG_OK;
}

struct ENTRY *FUNC(__has_duplicate_chained)(struct CVX_SNAME *self, CVX_KEY *key,
                                            struct ENTRY *entry)
{
    struct ENTRY *probe = entry;
    while (probe)
    {
        if (self->vtabk->comp(key, &probe->key) == 0)
            return probe;

        probe = probe->next;
    }

    return NULL;
}

void FUNC(__drop_node)(struct CVX_SNAME *self, struct NODE **root)
{
    if (*root == NULL)
        return;

    if ((*root)->type == CVX_HAMT_NODE_LEAF)
    {
        FUNC(__drop_node_leaf)(self, root);
    }
    else if ((*root)->type == CVX_HAMT_NODE_INTERNAL)
    {
        struct INTERNAL *node = &(*root)->as.internal;
        size_t count = cvx_popcount(node->bitmap);

        for (size_t i = 0; i < count; i++)
        {
            FUNC(__drop_node)(self, &node->children[i]);
        }

        cvx_free((*root)->as.internal.children);
        cvx_free(*root);
        *root = NULL;
    }
}

void FUNC(__drop_node_leaf)(struct CVX_SNAME *self, struct NODE **leaf)
{
    struct ENTRY *curr = (*leaf)->as.leaf.next;
    while (curr)
    {
        struct ENTRY *next = curr->next;
        FUNC(__drop_entry)(self, &curr);
        curr = next;
    }

    if (self->vtabk && self->vtabk->drop)
        self->vtabk->drop(&(*leaf)->as.leaf.key);
    if (self->vtabv && self->vtabv->drop)
        self->vtabv->drop(&(*leaf)->as.leaf.val);

    cvx_free(*leaf);
    *leaf = NULL;
}

void FUNC(__drop_entry)(struct CVX_SNAME *self, struct ENTRY **entry)
{

    if (self->vtabk && self->vtabk->drop)
        self->vtabk->drop(&(*entry)->key);
    if (self->vtabv && self->vtabv->drop)
        self->vtabv->drop(&(*entry)->val);
    cvx_free(*entry);
    *entry = NULL;
}
