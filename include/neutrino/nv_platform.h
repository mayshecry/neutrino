#ifndef NV_PLATFORM_H
#define NV_PLATFORM_H

#include "nv_core.h"
#include "nv_config.h"
#include "nv_event.h"

typedef struct nv_window nv_window;

typedef struct nv_window_desc {
    const char *title;
    int width;
    int height;
    bool resizable;
    bool visible;
    int x;
    int y;
} nv_window_desc;

typedef struct nv_platform nv_platform;

nv_platform *nv_platform_create(const nv_config *config);
void nv_platform_destroy(nv_platform *platform);
const char *nv_platform_name(const nv_platform *platform);

nv_window *nv_window_create(nv_platform *platform, const nv_window_desc *desc);
void nv_window_destroy(nv_platform *platform, nv_window *window);
void nv_window_show(nv_platform *platform, nv_window *window);
void nv_window_hide(nv_platform *platform, nv_window *window);
void nv_window_set_title(nv_platform *platform, nv_window *window, const char *title);
void nv_window_set_size(nv_platform *platform, nv_window *window, int width, int height);
void nv_window_size(const nv_platform *platform, const nv_window *window, int *width, int *height);
void nv_window_position(const nv_platform *platform, const nv_window *window, int *x, int *y);
void *nv_window_native_handle(nv_window *window);
uint32_t *nv_window_framebuffer(nv_window *window, int *pitch_bytes);
void nv_window_invalidate(nv_window *window);
void nv_window_present(nv_platform *platform, nv_window *window);

bool nv_platform_poll(nv_platform *platform, nv_event_queue *queue);
void nv_platform_wait(nv_platform *platform, float seconds);
double nv_platform_now(nv_platform *platform);

#endif
