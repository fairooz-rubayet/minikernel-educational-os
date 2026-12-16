#include "minikernel.h"

/* Bump allocator over a static arena: allocations only move forward,
 * nothing is ever freed.  Deliberately the simplest correct memory
 * demonstration (no paging is enabled yet — see README limitations). */
#define ARENA_MAX (64u * 1024u)

static unsigned char arena[ARENA_MAX] __attribute__((aligned(16)));
static unsigned int arena_used = 0;
static unsigned int arena_total = ARENA_MAX;

void kmalloc_init(unsigned int arena_bytes) {
    arena_total = arena_bytes < ARENA_MAX ? arena_bytes : ARENA_MAX;
    arena_used = 0;
}

void* kmalloc(unsigned int size) {
    unsigned int aligned = (arena_used + 15u) & ~15u;
    if (aligned + size > arena_total) return NULL;
    void* p = arena + aligned;
    arena_used = aligned + size;
    memset(p, 0, size);
    return p;
}

void memory_stats(unsigned int* used, unsigned int* total) {
    *used = arena_used;
    *total = arena_total;
}
