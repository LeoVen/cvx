#ifndef ARENA_H
#define ARENA_H

#include <stddef.h>

// A fixed-size bump allocator. Allocations are released all at once by
// arena_reset. The cvx hooks take no context, so they allocate from the arena
// selected with arena_use.
struct arena
{
    unsigned char *memory;
    size_t capacity;
    size_t used;
    size_t peak;
    size_t total;
};

// memory must be aligned for max_align_t
void arena_init(struct arena *arena, void *memory, size_t capacity);
void arena_reset(struct arena *arena);
void arena_use(struct arena *arena);

void *arena_malloc(size_t size);
void *arena_realloc(void *ptr, size_t size);
void arena_free(void *ptr);
char *arena_strndup(const char *str, size_t length);

#endif /* ARENA_H */
