#ifndef NV_APP_H
#define NV_APP_H

#include "nv_core.h"
#include "nv_config.h"
#include "nv_event.h"
#include "nv_platform.h"
#include "nv_render.h"
#include "nv_ui.h"

typedef struct nv_app nv_app;

typedef struct nv_app_desc {
    nv_config config;
    const char *title;
    int width;
    int height;
} nv_app_desc;

typedef void (*nv_app_event_fn)(nv_app *app, const nv_event *event, void *user_data);
typedef void (*nv_app_frame_fn)(nv_app *app, void *user_data);
typedef void (*nv_app_init_fn)(nv_app *app, void *user_data);
typedef void (*nv_app_shutdown_fn)(nv_app *app, void *user_data);

nv_app_desc nv_app_desc_default(void);
nv_app *nv_app_create(const nv_app_desc *desc);
void nv_app_destroy(nv_app *app);

void nv_app_set_init(nv_app *app, nv_app_init_fn fn, void *user_data);
void nv_app_set_event(nv_app *app, nv_app_event_fn fn, void *user_data);
void nv_app_set_frame(nv_app *app, nv_app_frame_fn fn, void *user_data);
void nv_app_set_shutdown(nv_app *app, nv_app_shutdown_fn fn, void *user_data);

int nv_app_run(nv_app *app);
void nv_app_quit(nv_app *app);
bool nv_app_is_running(const nv_app *app);

nv_window *nv_app_window(nv_app *app);
nv_canvas *nv_app_canvas(nv_app *app);
nv_ui *nv_app_ui(nv_app *app);
nv_font *nv_app_font(nv_app *app);
nv_input *nv_app_input(nv_app *app);
nv_platform *nv_app_platform(nv_app *app);
const nv_config *nv_app_config(const nv_app *app);
void nv_app_set_userdata(nv_app *app, void *user_data);
void *nv_app_userdata(nv_app *app);

void nv_app_request_frame(nv_app *app);
double nv_app_delta_time(const nv_app *app);
double nv_app_elapsed(const nv_app *app);
uint64_t nv_app_frame_count(const nv_app *app);
float nv_app_fps(const nv_app *app);

void nv_app_set_frame_rate(nv_app *app, int fps);
int nv_app_frame_rate(const nv_app *app);

#endif
