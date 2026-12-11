#define _POSIX_C_SOURCE 200809L

#include "neutrino/nv_core.h"
#include "neutrino/nv_config.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static nv_rect g_dummy_rect;
static nv_mem_stats g_mem_stats;
static nv_log_level g_log_level = NV_LOG_MIN_LEVEL;
static FILE *g_log_file;

static void *default_alloc(size_t size, void *ud) {
    (void)ud;
    return malloc(size);
}

static void *default_realloc(void *ptr, size_t old_size, size_t new_size, void *ud) {
    (void)old_size;
    (void)ud;
    return realloc(ptr, new_size);
}

static void default_free(void *ptr, void *ud) {
    (void)ud;
    free(ptr);
}

static const nv_allocator g_default_allocator = {
    default_alloc,
    default_realloc,
    default_free,
    NULL
};

nv_rect nv_rect_make(float x, float y, float w, float h) {
    nv_rect r;
    r.x = x;
    r.y = y;
    r.w = w;
    r.h = h;
    return r;
}

bool nv_rect_contains(nv_rect r, float x, float y) {
    return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h;
}

nv_rect nv_rect_intersect(nv_rect a, nv_rect b) {
    float x0 = a.x > b.x ? a.x : b.x;
    float y0 = a.y > b.y ? a.y : b.y;
    float x1 = (a.x + a.w) < (b.x + b.w) ? (a.x + a.w) : (b.x + b.w);
    float y1 = (a.y + a.h) < (b.y + b.h) ? (a.y + a.h) : (b.y + b.h);
    if (x1 <= x0 || y1 <= y0) {
        return nv_rect_make(0, 0, 0, 0);
    }
    return nv_rect_make(x0, y0, x1 - x0, y1 - y0);
}

bool nv_rect_empty(nv_rect r) {
    return r.w <= 0.0f || r.h <= 0.0f;
}

nv_rect nv_rect_grow(nv_rect r, float amount) {
    return nv_rect_make(r.x - amount, r.y - amount, r.w + amount * 2.0f, r.h + amount * 2.0f);
}

uint32_t nv_hash_u32(uint32_t seed, uint32_t value) {
    uint32_t h = seed ^ value;
    h *= 0x9E3779B1u;
    h ^= h >> 16;
    h *= 0x85EBCA6Bu;
    h ^= h >> 13;
    h *= 0xC2B2AE35u;
    h ^= h >> 16;
    return h;
}

uint32_t nv_hash_bytes(uint32_t seed, const void *data, size_t len) {
    const uint8_t *p = (const uint8_t *)data;
    uint32_t h = seed;
    size_t i;
    for (i = 0; i < len; i++) {
        h ^= p[i];
        h *= 0x01000193u;
    }
    h ^= h >> 16;
    h *= 0x7FEB352Du;
    h ^= h >> 15;
    return h;
}

uint32_t nv_hash_str(uint32_t seed, const char *str) {
    return nv_hash_bytes(seed, str, strlen(str));
}

const nv_allocator *nv_default_allocator(void) {
    return &g_default_allocator;
}

static void mem_track_alloc(size_t size) {
    g_mem_stats.alloc_count++;
    g_mem_stats.live_bytes += size;
    if (g_mem_stats.live_bytes > g_mem_stats.peak_bytes) {
        g_mem_stats.peak_bytes = g_mem_stats.live_bytes;
    }
}

static void mem_track_free(size_t size) {
    g_mem_stats.free_count++;
    if (g_mem_stats.live_bytes >= size) {
        g_mem_stats.live_bytes -= size;
    } else {
        g_mem_stats.live_bytes = 0;
    }
}

void *nv_alloc(size_t size) {
    void *ptr = g_default_allocator.alloc(size, g_default_allocator.ud);
    if (ptr) {
        mem_track_alloc(size);
    }
    return ptr;
}

void *nv_calloc(size_t count, size_t size) {
    void *ptr = nv_alloc(count * size);
    if (ptr) {
        memset(ptr, 0, count * size);
    }
    return ptr;
}

void *nv_realloc(void *ptr, size_t old_size, size_t new_size) {
    void *out = g_default_allocator.realloc(ptr, old_size, new_size, g_default_allocator.ud);
    if (out) {
        g_mem_stats.live_bytes -= old_size;
        mem_track_alloc(new_size);
    }
    return out;
}

void nv_free(void *ptr, size_t size) {
    if (!ptr) {
        return;
    }
    mem_track_free(size);
    g_default_allocator.free(ptr, g_default_allocator.ud);
}

void nv_mem_stats_get(nv_mem_stats *out) {
    if (out) {
        *out = g_mem_stats;
    }
}

void nv_mem_stats_reset(void) {
    memset(&g_mem_stats, 0, sizeof(g_mem_stats));
}

struct nv_arena_block {
    nv_arena_block *next;
    size_t used;
    size_t capacity;
    uint8_t data[];
};

void nv_arena_init(nv_arena *arena, size_t block_size, const nv_allocator *allocator) {
    arena->head = NULL;
    arena->block_size = block_size < 1024 ? 1024 : block_size;
    arena->total_bytes = 0;
    arena->allocator = allocator ? allocator : &g_default_allocator;
}

static nv_arena_block *arena_new_block(nv_arena *arena, size_t min_size) {
    size_t cap = arena->block_size;
    if (min_size > cap) {
        cap = min_size;
    }
    nv_arena_block *block = (nv_arena_block *)arena->allocator->alloc(sizeof(nv_arena_block) + cap, arena->allocator->ud);
    if (!block) {
        return NULL;
    }
    block->next = arena->head;
    block->used = 0;
    block->capacity = cap;
    arena->head = block;
    arena->total_bytes += sizeof(nv_arena_block) + cap;
    return block;
}

void *nv_arena_alloc(nv_arena *arena, size_t size) {
    size_t align = 8;
    size = (size + align - 1) & ~(align - 1);
    if (!arena->head || arena->head->used + size > arena->head->capacity) {
        if (!arena_new_block(arena, size)) {
            return NULL;
        }
    }
    void *ptr = arena->head->data + arena->head->used;
    arena->head->used += size;
    return ptr;
}

void *nv_arena_calloc(nv_arena *arena, size_t size) {
    void *ptr = nv_arena_alloc(arena, size);
    if (ptr) {
        memset(ptr, 0, size);
    }
    return ptr;
}

char *nv_arena_strdup(nv_arena *arena, const char *str) {
    size_t len = strlen(str) + 1;
    char *out = (char *)nv_arena_alloc(arena, len);
    if (out) {
        memcpy(out, str, len);
    }
    return out;
}

void nv_arena_reset(nv_arena *arena) {
    nv_arena_block *b = arena->head;
    while (b) {
        b->used = 0;
        b = b->next;
    }
}

void nv_arena_destroy(nv_arena *arena) {
    nv_arena_block *b = arena->head;
    while (b) {
        nv_arena_block *next = b->next;
        arena->allocator->free(b, arena->allocator->ud);
        b = next;
    }
    arena->head = NULL;
    arena->total_bytes = 0;
}

void nv_log_set_level(nv_log_level level) {
    g_log_level = level;
}

nv_log_level nv_log_get_level(void) {
    return g_log_level;
}

void nv_log_set_file(void *file) {
    g_log_file = (FILE *)file;
}

static const char *log_level_name(nv_log_level level) {
    switch (level) {
        case NV_LOG_TRACE: return "TRACE";
        case NV_LOG_DEBUG: return "DEBUG";
        case NV_LOG_INFO: return "INFO";
        case NV_LOG_WARN: return "WARN";
        case NV_LOG_ERROR: return "ERROR";
        default: return "OFF";
    }
}

static void log_vprint(nv_log_level level, const char *fmt, va_list args) {
    FILE *out = g_log_file ? g_log_file : stderr;
    fprintf(out, "[neutrino] [%s] ", log_level_name(level));
    vfprintf(out, fmt, args);
    fputc('\n', out);
    fflush(out);
}

void nv_log(nv_log_level level, const char *fmt, ...) {
    if (level < g_log_level || level >= NV_LOG_OFF) {
        return;
    }
    va_list args;
    va_start(args, fmt);
    log_vprint(level, fmt, args);
    va_end(args);
}

#define NV_LOG_FN(name, level) \
    void name(const char *fmt, ...) { \
        if (level < g_log_level) { return; } \
        va_list args; \
        va_start(args, fmt); \
        log_vprint(level, fmt, args); \
        va_end(args); \
    }

NV_LOG_FN(nv_log_trace, NV_LOG_TRACE)
NV_LOG_FN(nv_log_debug, NV_LOG_DEBUG)
NV_LOG_FN(nv_log_info, NV_LOG_INFO)
NV_LOG_FN(nv_log_warn, NV_LOG_WARN)
NV_LOG_FN(nv_log_error, NV_LOG_ERROR)

uint64_t nv_time_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

/*
Timing bullhi

*/
double nv_time_seconds(void) {
    return (double)nv_time_ns() / 1e9;
}

void nv_sleep_ns(uint64_t ns) {
    struct timespec ts;
    ts.tv_sec = (time_t)(ns / 1000000000ull);
    ts.tv_nsec = (long)(ns % 1000000000ull);
    nanosleep(&ts, NULL);
}

const char *nv_version_string(void) {
    return NV_VERSION_STRING;
}

nv_rect *nv_core_dummy_rect(void) {
    return &g_dummy_rect;
}
