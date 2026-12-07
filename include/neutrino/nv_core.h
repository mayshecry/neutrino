#ifndef NV_CORE_H
#define NV_CORE_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#define NV_VERSION_MAJOR 0
#define NV_VERSION_MINOR 1
#define NV_VERSION_PATCH 0
#define NV_VERSION_STRING "0.1.0"

#define NV_ARRAY_LEN(a) ((int)(sizeof(a) / sizeof((a)[0])))

typedef uint32_t nv_color;

#define NV_RGB(r, g, b) ((nv_color)(0xFF000000u | ((nv_color)(r) << 16) | ((nv_color)(g) << 8) | (nv_color)(b)))
#define NV_RGBA(r, g, b, a) ((nv_color)(((nv_color)(a) << 24) | ((nv_color)(r) << 16) | ((nv_color)(g) << 8) | (nv_color)(b)))
#define NV_COLOR_R(c) (((c) >> 16) & 0xFFu)
#define NV_COLOR_G(c) (((c) >> 8) & 0xFFu)
#define NV_COLOR_B(c) ((c) & 0xFFu)
#define NV_COLOR_A(c) (((c) >> 24) & 0xFFu)

typedef struct nv_vec2 {
    float x;
    float y;
} nv_vec2;

typedef struct nv_rect {
    float x;
    float y;
    float w;
    float h;
} nv_rect;

typedef enum nv_log_level {
    NV_LOG_TRACE = 0,
    NV_LOG_DEBUG = 1,
    NV_LOG_INFO = 2,
    NV_LOG_WARN = 3,
    NV_LOG_ERROR = 4,
    NV_LOG_OFF = 5
} nv_log_level;

typedef void *(*nv_alloc_fn)(size_t size, void *ud);
typedef void *(*nv_realloc_fn)(void *ptr, size_t old_size, size_t new_size, void *ud);
typedef void (*nv_free_fn)(void *ptr, void *ud);

typedef struct nv_allocator {
    nv_alloc_fn alloc;
    nv_realloc_fn realloc;
    nv_free_fn free;
    void *ud;
} nv_allocator;

typedef struct nv_mem_stats {
    uint64_t alloc_count;
    uint64_t free_count;
    uint64_t live_bytes;
    uint64_t peak_bytes;
} nv_mem_stats;

typedef struct nv_arena_block nv_arena_block;

typedef struct nv_arena {
    nv_arena_block *head;
    size_t block_size;
    size_t total_bytes;
    const nv_allocator *allocator;
} nv_arena;

nv_rect nv_rect_make(float x, float y, float w, float h);
bool nv_rect_contains(nv_rect r, float x, float y);
nv_rect nv_rect_intersect(nv_rect a, nv_rect b);
bool nv_rect_empty(nv_rect r);
nv_rect nv_rect_grow(nv_rect r, float amount);

uint32_t nv_hash_u32(uint32_t seed, uint32_t value);
uint32_t nv_hash_bytes(uint32_t seed, const void *data, size_t len);
uint32_t nv_hash_str(uint32_t seed, const char *str);

const nv_allocator *nv_default_allocator(void);
void *nv_alloc(size_t size);
void *nv_calloc(size_t count, size_t size);
void *nv_realloc(void *ptr, size_t old_size, size_t new_size);
void nv_free(void *ptr, size_t size);
void nv_mem_stats_get(nv_mem_stats *out);
void nv_mem_stats_reset(void);

void nv_arena_init(nv_arena *arena, size_t block_size, const nv_allocator *allocator);
void *nv_arena_alloc(nv_arena *arena, size_t size);
void *nv_arena_calloc(nv_arena *arena, size_t size);
char *nv_arena_strdup(nv_arena *arena, const char *str);
void nv_arena_reset(nv_arena *arena);
void nv_arena_destroy(nv_arena *arena);

void nv_log_set_level(nv_log_level level);
nv_log_level nv_log_get_level(void);
void nv_log_set_file(void *file);
void nv_log(nv_log_level level, const char *fmt, ...);
void nv_log_trace(const char *fmt, ...);
void nv_log_debug(const char *fmt, ...);
void nv_log_info(const char *fmt, ...);
void nv_log_warn(const char *fmt, ...);
void nv_log_error(const char *fmt, ...);

uint64_t nv_time_ns(void);
double nv_time_seconds(void);
void nv_sleep_ns(uint64_t ns);

const char *nv_version_string(void);

#endif
