#ifndef NV_CONFIG_H
#define NV_CONFIG_H

#include "nv_core.h"

#ifndef NV_MAX_WINDOWS
#define NV_MAX_WINDOWS 8
#endif

#ifndef NV_EVENT_QUEUE_SIZE
#define NV_EVENT_QUEUE_SIZE 256
#endif

#ifndef NV_UI_ID_STACK_DEPTH
#define NV_UI_ID_STACK_DEPTH 16
#endif

#ifndef NV_UI_CLIP_STACK_DEPTH
#define NV_UI_CLIP_STACK_DEPTH 16
#endif

#ifndef NV_ENABLE_X11
#define NV_ENABLE_X11 1
#endif

#ifndef NV_ENABLE_X11_SHM
#define NV_ENABLE_X11_SHM 1
#endif

#ifndef NV_ENABLE_TTF
#define NV_ENABLE_TTF 1
#endif

#ifndef NV_DEFAULT_TARGET_FPS
#define NV_DEFAULT_TARGET_FPS 60
#endif

#ifndef NV_LOG_MIN_LEVEL
#define NV_LOG_MIN_LEVEL NV_LOG_TRACE
#endif

typedef struct nv_kv_pair {
    const char *key;
    const char *value;
} nv_kv_pair;

typedef struct nv_config {
    const char *title;
    int width;
    int height;
    bool resizable;
    bool visible;
    int target_fps;
    nv_log_level log_level;
    const char *font_path;
    float font_size;
    const char *config_path;
    void *user_data;
    nv_allocator allocator;
    nv_kv_pair *extra;
    int extra_count;
    char **owned;
    int owned_count;
} nv_config;

nv_config nv_config_default(void);
void nv_config_apply_default_allocator(nv_config *config);
void nv_config_free(nv_config *config);
bool nv_config_load_file(nv_config *config, const char *path);
bool nv_config_load_env(nv_config *config, const char *prefix);
bool nv_config_set(nv_config *config, const char *key, const char *value);
const char *nv_config_get(const nv_config *config, const char *key);
void nv_config_set_extra(nv_config *config, const char *key, const char *value);
const char *nv_config_get_extra(const nv_config *config, const char *key);

#endif
