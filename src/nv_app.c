#include "neutrino/nv_app.h"

#include <string.h>
#include <stdlib.h>

struct nv_app {
    nv_config config;
    nv_platform *platform;
    nv_window *window;
    nv_canvas *canvas;
    nv_ui *ui;
    nv_font *font;
    nv_input input;
    nv_event_queue queue;
    nv_app_event_fn event_fn;
    nv_app_frame_fn frame_fn;
    nv_app_init_fn init_fn;
    nv_app_shutdown_fn shutdown_fn;
    void *user_data;
    bool running;
    bool frame_requested;
    uint64_t frame_count;
    uint64_t last_frame_ns;
    uint64_t start_ns;
    double delta;
    double fps;
    double fps_accum;
    int fps_frames;
    int target_fps;
};

nv_app_desc nv_app_desc_default(void) {
    nv_app_desc desc;
    memset(&desc, 0, sizeof(desc));
    desc.config = nv_config_default();
    desc.title = desc.config.title;
    desc.width = desc.config.width;
    desc.height = desc.config.height;
    return desc;
}

static void apply_event_to_input(nv_input *input, const nv_event *ev) {
    switch (ev->type) {
        case NV_EVENT_KEY_DOWN:
            if (ev->data.key.key > 0 && ev->data.key.key < NV_KEY_COUNT) {
                input->key_down[ev->data.key.key] = true;
                input->key_pressed[ev->data.key.key] = true;
            }
            break;
        case NV_EVENT_KEY_UP:
            if (ev->data.key.key > 0 && ev->data.key.key < NV_KEY_COUNT) {
                input->key_down[ev->data.key.key] = false;
                input->key_released[ev->data.key.key] = true;
            }
            break;
        case NV_EVENT_TEXT: {
            int len = ev->data.text.length;
            if (len > 0) {
                int space = (int)sizeof(input->text) - 1 - input->text_length;
                if (len > space) len = space;
                if (len > 0) {
                    memcpy(input->text + input->text_length, ev->data.text.text, (size_t)len);
                    input->text_length += len;
                    input->text[input->text_length] = '\0';
                }
            }
            break;
        }
        case NV_EVENT_MOUSE_DOWN:
            if (ev->data.mouse.button >= 0 && ev->data.mouse.button < NV_MOUSE_BUTTON_COUNT) {
                input->mouse_down[ev->data.mouse.button] = true;
                input->mouse_pressed[ev->data.mouse.button] = true;
            }
            input->mouse_x = ev->data.mouse.x;
            input->mouse_y = ev->data.mouse.y;
            break;
        case NV_EVENT_MOUSE_UP:
            if (ev->data.mouse.button >= 0 && ev->data.mouse.button < NV_MOUSE_BUTTON_COUNT) {
                input->mouse_down[ev->data.mouse.button] = false;
                input->mouse_released[ev->data.mouse.button] = true;
            }
            input->mouse_x = ev->data.mouse.x;
            input->mouse_y = ev->data.mouse.y;
            break;
        case NV_EVENT_MOUSE_MOVE:
            input->mouse_dx += ev->data.motion.x - input->mouse_x;
            input->mouse_dy += ev->data.motion.y - input->mouse_y;
            input->mouse_x = ev->data.motion.x;
            input->mouse_y = ev->data.motion.y;
            break;
        case NV_EVENT_MOUSE_WHEEL:
            input->wheel_dx += ev->data.wheel.dx;
            input->wheel_dy += ev->data.wheel.dy;
            break;
        case NV_EVENT_WINDOW_FOCUS:
            input->focused = true;
            break;
        case NV_EVENT_WINDOW_BLUR:
            input->focused = false;
            memset(input->mouse_down, 0, sizeof(input->mouse_down));
            memset(input->key_down, 0, sizeof(input->key_down));
            break;
        default:
            break;
    }
}

nv_app *nv_app_create(const nv_app_desc *desc) {
    nv_app *app = (nv_app *)nv_calloc(1, sizeof(nv_app));
    if (!app) return NULL;

    if (desc) {
        app->config = desc->config;
    } else {
        app->config = nv_config_default();
    }
    if (app->config.title == NULL) app->config.title = "Neutrino";
    if (app->config.width <= 0) app->config.width = 1024;
    if (app->config.height <= 0) app->config.height = 768;
    app->target_fps = app->config.target_fps;

    nv_log_set_level(app->config.log_level);

    if (app->config.config_path) {
        nv_config_load_file(&app->config, app->config.config_path);
    }
    nv_config_load_env(&app->config, "NEUTRINO");

    app->platform = nv_platform_create(&app->config);
    if (!app->platform) {
        nv_free(app, sizeof(nv_app));
        return NULL;
    }

    nv_window_desc wdesc;
    memset(&wdesc, 0, sizeof(wdesc));
    wdesc.title = desc && desc->title ? desc->title : app->config.title;
    wdesc.width = desc && desc->width > 0 ? desc->width : app->config.width;
    wdesc.height = desc && desc->height > 0 ? desc->height : app->config.height;
    wdesc.resizable = app->config.resizable;
    wdesc.visible = app->config.visible;
    wdesc.x = 0;
    wdesc.y = 0;

    app->window = nv_window_create(app->platform, &wdesc);
    if (!app->window) {
        nv_platform_destroy(app->platform);
        nv_free(app, sizeof(nv_app));
        return NULL;
    }

    app->canvas = nv_canvas_create(wdesc.width, wdesc.height);
    {
        int pitch = 0;
        uint32_t *fb = nv_window_framebuffer(app->window, &pitch);
        if (fb && pitch > 0) {
            if (app->canvas->own_pixels && app->canvas->pixels) {
                nv_free(app->canvas->pixels, (size_t)app->canvas->stride * (size_t)app->canvas->height * sizeof(uint32_t));
            }
            app->canvas->pixels = fb;
            app->canvas->width = wdesc.width;
            app->canvas->height = wdesc.height;
            app->canvas->stride = pitch / 4;
            app->canvas->own_pixels = false;
            app->canvas->clip = nv_rect_make(0, 0, (float)wdesc.width, (float)wdesc.height);
        }
    }
    app->font = nv_font_load(app->config.font_path, app->config.font_size);
    nv_ui_style style = nv_ui_style_default_dark();
    style.font_size = app->config.font_size;
    app->ui = nv_ui_create(app->canvas, &app->input, &style);
    nv_ui_set_font(app->ui, app->font);
    app->font = NULL;

    nv_event_queue_init(&app->queue);
    app->user_data = app->config.user_data;
    app->running = false;
    app->frame_requested = true;
    app->last_frame_ns = nv_time_ns();
    app->start_ns = app->last_frame_ns;

    nv_log_info("neutrino %s ready (%s backend, %dx%d)",
                nv_version_string(), nv_platform_name(app->platform),
                wdesc.width, wdesc.height);
    return app;
}

void nv_app_destroy(nv_app *app) {
    if (!app) return;
    if (app->ui) nv_ui_destroy(app->ui);
    if (app->font) nv_font_destroy(app->font);
    if (app->canvas) nv_canvas_destroy(app->canvas);
    if (app->window) nv_window_destroy(app->platform, app->window);
    if (app->platform) nv_platform_destroy(app->platform);
    nv_free(app, sizeof(nv_app));
}

void nv_app_set_init(nv_app *app, nv_app_init_fn fn, void *user_data) {
    app->init_fn = fn;
    if (user_data) app->user_data = user_data;
}

void nv_app_set_event(nv_app *app, nv_app_event_fn fn, void *user_data) {
    app->event_fn = fn;
    if (user_data) app->user_data = user_data;
}

void nv_app_set_frame(nv_app *app, nv_app_frame_fn fn, void *user_data) {
    app->frame_fn = fn;
    if (user_data) app->user_data = user_data;
}

void nv_app_set_shutdown(nv_app *app, nv_app_shutdown_fn fn, void *user_data) {
    app->shutdown_fn = fn;
    if (user_data) app->user_data = user_data;
}

static void app_pump_events(nv_app *app) {
    nv_input_begin_frame(&app->input);
    nv_platform_poll(app->platform, &app->queue);

    nv_event ev;
    while (nv_event_queue_pop(&app->queue, &ev)) {
        switch (ev.type) {
            case NV_EVENT_QUIT:
            case NV_EVENT_WINDOW_CLOSE:
                app->running = false;
                break;
            case NV_EVENT_WINDOW_RESIZE:
                if (ev.data.resize.width > 0 && ev.data.resize.height > 0) {
                    int pitch = 0;
                    uint32_t *fb = nv_window_framebuffer(app->window, &pitch);
                    if (fb && pitch > 0) {
                        if (app->canvas->own_pixels && app->canvas->pixels) {
                            nv_free(app->canvas->pixels, (size_t)app->canvas->stride * (size_t)app->canvas->height * sizeof(uint32_t));
                        }
                        app->canvas->pixels = fb;
                        app->canvas->width = ev.data.resize.width;
                        app->canvas->height = ev.data.resize.height;
                        app->canvas->stride = pitch / 4;
                        app->canvas->own_pixels = false;
                        app->canvas->clip = nv_rect_make(0, 0, (float)ev.data.resize.width, (float)ev.data.resize.height);
                    } else {
                        nv_canvas_resize(app->canvas, ev.data.resize.width, ev.data.resize.height);
                    }
                }
                break;
            default:
                break;
        }
        apply_event_to_input(&app->input, &ev);
        if (app->event_fn) {
            app->event_fn(app, &ev, app->user_data);
        }
    }

}

int nv_app_run(nv_app *app) {
    if (!app) return 1;
    app->running = true;

    if (app->init_fn) {
        app->init_fn(app, app->user_data);
    }

    uint64_t last_tick = nv_time_ns();
    app->last_frame_ns = last_tick;

    while (app->running) {
        uint64_t frame_start = nv_time_ns();
        double elapsed_frame = (double)(frame_start - app->last_frame_ns) / 1e9;
        app->delta = elapsed_frame;
        app->last_frame_ns = frame_start;

        if (app->target_fps < 0 && !app->frame_requested) {
            nv_platform_wait(app->platform, 0.01f);
            app_pump_events(app);
            continue;
        }

        app_pump_events(app);
        if (!app->running) break;

        nv_window_invalidate(app->window);
        nv_ui_begin_frame(app->ui);

        if (app->frame_fn) {
            app->frame_fn(app, app->user_data);
        }

        nv_ui_end_frame(app->ui);
        nv_window_present(app->platform, app->window);
        app->frame_requested = false;
        app->frame_count++;

        app->fps_frames++;
        uint64_t now = nv_time_ns();

        uint64_t frame_budget_ns = app->target_fps > 0 ? (uint64_t)(1000000000.0 / app->target_fps) : 0;
        if (frame_budget_ns > 0) {
            uint64_t spent = now - frame_start;
            if (spent < frame_budget_ns) {
                nv_sleep_ns(frame_budget_ns - spent);
            }
        }

        uint64_t tick_now = nv_time_ns();
        double tick_dt = (double)(tick_now - last_tick) / 1e9;
        if (tick_dt >= 0.5) {
            app->fps = app->fps_frames / tick_dt;
            app->fps_frames = 0;
            last_tick = tick_now;
        }
        (void)elapsed_frame;
        (void)app->fps_accum;
    }

    if (app->shutdown_fn) {
        app->shutdown_fn(app, app->user_data);
    }
    return 0;
}

void nv_app_quit(nv_app *app) {
    app->running = false;
}

bool nv_app_is_running(const nv_app *app) {
    return app->running;
}

nv_window *nv_app_window(nv_app *app) { return app->window; }
nv_canvas *nv_app_canvas(nv_app *app) { return app->canvas; }
nv_ui *nv_app_ui(nv_app *app) { return app->ui; }
nv_font *nv_app_font(nv_app *app) { return nv_ui_font(app->ui); }
nv_input *nv_app_input(nv_app *app) { return &app->input; }
nv_platform *nv_app_platform(nv_app *app) { return app->platform; }
const nv_config *nv_app_config(const nv_app *app) { return &app->config; }

void nv_app_set_userdata(nv_app *app, void *user_data) { app->user_data = user_data; }
void *nv_app_userdata(nv_app *app) { return app->user_data; }

void nv_app_request_frame(nv_app *app) { app->frame_requested = true; }

double nv_app_delta_time(const nv_app *app) { return app->delta; }

double nv_app_elapsed(const nv_app *app) {
    return (double)(nv_time_ns() - app->start_ns) / 1e9;
}

uint64_t nv_app_frame_count(const nv_app *app) { return app->frame_count; }
float nv_app_fps(const nv_app *app) { return (float)app->fps; }

void nv_app_set_frame_rate(nv_app *app, int fps) { app->target_fps = fps; }
int nv_app_frame_rate(const nv_app *app) { return app->target_fps; }
