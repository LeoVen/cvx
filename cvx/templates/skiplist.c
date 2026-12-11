#include "skiplist.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// Not part of the public API.
// clang-format off
static uint64_t FUNC(__splitmix64)(uint64_t *state);
// clang-format on

#ifdef CVX_KIND_MAP
enum cvx_flags FUNC(_init)(struct CVX_SNAME *self, struct VTAB_K *vtabk, struct VTAB_V *vtabv,
                           uint64_t seed)
#else
enum cvx_flags FUNC(_init)(struct CVX_SNAME *self, struct VTAB_K *vtabk, uint64_t seed)
#endif
{
    *self = (struct CVX_SNAME){ 0 };

    if (!vtabk || !vtabk->comp)
        return CVX_FLAG_VTAB;

    self->vtabk = vtabk;
#ifdef CVX_KIND_MAP
    self->vtabv = vtabv;
#endif
    self->rng = seed;
    self->head = NULL; // TODO: init head
    self->tail = NULL; // TODO: init tail

    return CVX_FLAG_OK;
}

void FUNC(_drop)(struct CVX_SNAME *self)
{
    if (!self)
        return;

    // TODO: implement
}

static uint64_t FUNC(__splitmix64)(uint64_t *state)
{
    *state += 0x9e3779b97f4a7c15ULL;
    uint64_t z = *state;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}
