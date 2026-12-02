#include "gc_word_list.h"
#include "word_list.h"
#include <gc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ROUNDS 10000
#define MIN_WORD_LENGTH 7

static const char *const lines[] = {
    "the quick brown fox jumps over the lazy dog",
    "garbage collected scratch lists live next to manually managed storage",
    "the collector reclaims every scratch list without a single drop call",
};

static int compare_words(char *const *left, char *const *right)
{
    return strcmp(*left, *right);
}

static void drop_word(char **word)
{
    free(*word);
}

static enum cvx_flags split_words(const char *line, struct GcWordList *out)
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

static enum cvx_flags keep_long_words(struct GcWordList *scratch, struct WordList *kept)
{
    for (size_t i = 0; i < gwl_count(scratch); i++)
    {
        char *word;
        enum cvx_flags flag = gwl_get(scratch, i, &word);

        if (flag != CVX_FLAG_OK)
            return flag;
        if (strlen(word) < MIN_WORD_LENGTH || wl_index_of(kept, word, NULL) == CVX_FLAG_OK)
            continue;

        char *copy = strdup(word);

        if (!copy)
            return CVX_FLAG_ALLOC;

        flag = wl_push(kept, wl_count(kept), copy);

        if (flag != CVX_FLAG_OK)
        {
            free(copy);
            return flag;
        }
    }

    return CVX_FLAG_OK;
}

static enum cvx_flags collect_long_words(struct WordList *kept)
{
    for (int round = 0; round < ROUNDS; round++)
    {
        for (size_t i = 0; i < sizeof(lines) / sizeof(lines[0]); i++)
        {
            struct GcWordList scratch;
            enum cvx_flags flag = split_words(lines[i], &scratch);

            if (flag == CVX_FLAG_OK)
                flag = keep_long_words(&scratch, kept);
            if (flag != CVX_FLAG_OK)
                return flag;
        }
    }

    return CVX_FLAG_OK;
}

int main(void)
{
    GC_INIT();

    struct WordListVtabV vtabv = {
        .comp = compare_words,
        .drop = drop_word,
    };
    struct WordList kept;
    enum cvx_flags flag = wl_init(&kept, &vtabv, 0);

    if (flag == CVX_FLAG_OK)
        flag = collect_long_words(&kept);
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
    printf("\ngc heap size:        %zu bytes\n", GC_get_heap_size());
    printf("gc allocated in total: %zu bytes\n", GC_get_total_bytes());

    wl_drop(&kept);

    return EXIT_SUCCESS;
}
