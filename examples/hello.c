#include "neutrino/neutrino.h"

#include <stdio.h>

typedef struct hello_state {
    int clicks;
    bool toggle;
} hello_state;

static hello_state g_state;

static void on_event(nv_app *app, const nv_event *ev, void *ud) {
    (void)ud;
    if (ev->type == NV_EVENT_WINDOW_CLOSE ||
        (ev->type == NV_EVENT_KEY_DOWN && ev->data.key.key == NV_KEY_ESCAPE)) {
        nv_app_quit(app);
    }
}

static void on_frame(nv_app *app, void *ud) {
    hello_state *s = (hello_state *)ud;
    nv_ui *ui = nv_app_ui(app);
    nv_canvas *canvas = nv_app_canvas(app);

    nv_canvas_clear(canvas, nv_ui_style_get(ui)->window_bg);
    nv_ui_begin_window(ui, nv_rect_make(0, 0, (float)canvas->width, (float)canvas->height));

    nv_ui_title(ui, "Hello, Neutrino!");
    nv_ui_label_colored(ui, "Pure C. No Chromium. No Node.", nv_ui_style_get(ui)->text_dim);
    nv_ui_separator(ui);

    if (nv_ui_button(ui, "Click me")) {
        s->clicks++;
    }
    nv_ui_checkbox(ui, "A toggle", &s->toggle);

    char buf[64];
    snprintf(buf, sizeof(buf), "Clicks: %d", s->clicks);
    nv_ui_label(ui, buf);

    nv_ui_end_window(ui);
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    nv_app_desc desc = nv_app_desc_default();
    desc.title = "Neutrino - Hello";
    desc.width = 480;
    desc.height = 360;

    nv_app *app = nv_app_create(&desc);
    if (!app) return 1;
    nv_app_set_event(app, on_event, NULL);
    nv_app_set_frame(app, on_frame, &g_state);
    int rc = nv_app_run(app);
    nv_app_destroy(app);
    return rc;
}
