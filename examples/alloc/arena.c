#include "arena.h"
#include <stdalign.h>
#include <string.h>

// Each allocation is preceded by its size, which arena_realloc needs to copy
// the old contents. The union keeps what follows aligned for any type.
union header
{
    size_t size;
    max_align_t align;
};

static struct arena *current = NULL;

static size_t align_up(size_t size)
{
    return (size + alignof(max_align_t) - 1) / alignof(max_align_t) * alignof(max_align_t);
}

void arena_init(struct arena *arena, void *memory, size_t capacity)
{
    *arena = (struct arena){ .memory = memory, .capacity = capacity };
}

void arena_reset(struct arena *arena)
{
    arena->used = 0;
}

void arena_use(struct arena *arena)
{
    current = arena;
}

void *arena_malloc(size_t size)
{
    if (!current || size > current->capacity)
        return NULL;

    size_t needed = sizeof(union header) + align_up(size);

    if (needed > current->capacity - current->used)
        return NULL;

    union header *header = (union header *)(current->memory + current->used);
    header->size = size;

    current->used += needed;
    current->total += needed;
    if (current->used > current->peak)
        current->peak = current->used;

    return header + 1;
}

void *arena_realloc(void *ptr, size_t size)
{
    if (!ptr)
        return arena_malloc(size);

    size_t old_size = ((union header *)ptr - 1)->size;

    if (size <= old_size)
        return ptr;

    void *result = arena_malloc(size);

    if (result)
        memcpy(result, ptr, old_size);

    return result;
}

void arena_free(void *ptr)
{
    (void)ptr;
}

char *arena_strndup(const char *str, size_t length)
{
    char *result = arena_malloc(length + 1);

    if (result)
    {
        memcpy(result, str, length);
        result[length] = '\0';
    }

    return result;
}
