#include "arena.h"
#include "arena_word_list.h"
#include "gc_word_list.h"
#include "word_list.h"
#include <gc.h>
#include <stdalign.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ROUNDS 10000
#define MIN_WORD_LENGTH 7
#define ARENA_CAPACITY 4096

static const char *const lines[] = {
    "the quick brown fox jumps over the lazy dog",
    "scratch lists live next to manually managed storage",
    "garbage collected lists need no drop call and arenas are reset at once",
    "Lorem ipsum dolor sit amet, consectetur adipiscing elit. Curabitur vitae tortor sed sem dignissim sodales. Fusce sed fermentum elit. Suspendisse eget nisl at felis molestie condimentum. Donec blandit mattis dui et lacinia. Suspendisse at diam sit amet libero blandit auctor. Ut eget molestie lacus. Duis hendrerit facilisis hendrerit."
};

static const size_t line_count = sizeof(lines) / sizeof(lines[0]);

static int compare_words(char *const *left, char *const *right)
{
    return strcmp(*left, *right);
}

static void drop_word(char **word)
{
    free(*word);
}

static enum cvx_flags keep_word(struct WordList *kept, const char *word)
{
    if (strlen(word) < MIN_WORD_LENGTH || wl_index_of(kept, (char *)word, NULL) == CVX_FLAG_OK)
        return CVX_FLAG_OK;

    char *copy = strdup(word);

    if (!copy)
        return CVX_FLAG_ALLOC;

    enum cvx_flags flag = wl_push(kept, wl_count(kept), copy);

    if (flag != CVX_FLAG_OK)
        free(copy);

    return flag;
}

static enum cvx_flags gc_split_words(const char *line, struct GcWordList *out)
{
    enum cvx_flags flag = gwl_init(out, NULL, 0);

    for (line += strspn(line, " "); flag == CVX_FLAG_OK && *line; line += strspn(line, " "))
    {
        size_t length = strcspn(line, " ");
        char *word = GC_STRNDUP(line, length);

        flag = word ? gwl_push(out, gwl_count(out), word) : CVX_FLAG_ALLOC;
        line += length;
    }

    return flag;
}

static enum cvx_flags gc_collect_long_words(struct WordList *kept)
{
    for (int round = 0; round < ROUNDS; round++)
    {
        for (size_t i = 0; i < line_count; i++)
        {
            struct GcWordList scratch;
            enum cvx_flags flag = gc_split_words(lines[i], &scratch);

            for (size_t j = 0; flag == CVX_FLAG_OK && j < gwl_count(&scratch); j++)
                flag = keep_word(kept, scratch.buffer[j]);
            if (flag != CVX_FLAG_OK)
                return flag;
        }
    }

    return CVX_FLAG_OK;
}

static enum cvx_flags arena_split_words(const char *line, struct ArenaWordList *out)
{
    enum cvx_flags flag = awl_init(out, NULL, 0);

    for (line += strspn(line, " "); flag == CVX_FLAG_OK && *line; line += strspn(line, " "))
    {
        size_t length = strcspn(line, " ");
        char *word = arena_strndup(line, length);

        flag = word ? awl_push(out, awl_count(out), word) : CVX_FLAG_ALLOC;
        line += length;
    }

    return flag;
}

static enum cvx_flags arena_collect_long_words(struct WordList *kept, struct arena *scratch_arena)
{
    arena_use(scratch_arena);

    for (int round = 0; round < ROUNDS; round++)
    {
        for (size_t i = 0; i < line_count; i++)
        {
            struct ArenaWordList scratch;
            enum cvx_flags flag = arena_split_words(lines[i], &scratch);

            for (size_t j = 0; flag == CVX_FLAG_OK && j < awl_count(&scratch); j++)
                flag = keep_word(kept, scratch.buffer[j]);
            if (flag != CVX_FLAG_OK)
                return flag;

            arena_reset(scratch_arena);
        }
    }

    return CVX_FLAG_OK;
}

int main(void)
{
    GC_INIT();

    alignas(max_align_t) static unsigned char arena_memory[ARENA_CAPACITY];
    struct arena scratch_arena;
    arena_init(&scratch_arena, arena_memory, sizeof(arena_memory));

    struct WordListVtabV vtabv = {
        .comp = compare_words,
        .drop = drop_word,
    };
    struct WordList kept;
    enum cvx_flags flag = wl_init(&kept, &vtabv, 0);

    if (flag == CVX_FLAG_OK)
        flag = gc_collect_long_words(&kept);
    if (flag == CVX_FLAG_OK)
        flag = arena_collect_long_words(&kept, &scratch_arena);
    if (flag == CVX_FLAG_OK)
        flag = wl_sort(&kept);

    if (flag != CVX_FLAG_OK)
    {
        fprintf(stderr, "error: %s\n", cvx_flags_str(flag));
        wl_drop(&kept);
        return EXIT_FAILURE;
    }

    for (size_t i = 0; i < wl_count(&kept); i++)
        printf("%s\n", kept.buffer[i]);

    GC_gcollect();
    printf("\ngc heap size:             %zu bytes\n", GC_get_heap_size());
    printf("gc allocated in total:    %zu bytes\n", GC_get_total_bytes());
    printf("arena peak:               %zu of %zu bytes\n", scratch_arena.peak,
           scratch_arena.capacity);
    printf("arena allocated in total: %zu bytes\n", scratch_arena.total);

    wl_drop(&kept);

    return EXIT_SUCCESS;
}
