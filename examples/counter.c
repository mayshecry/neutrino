#include "neutrino/neutrino.h"

#include <stdio.h>
#include <string.h>

typedef struct demo_state {
    int clicks;
    float volume;
    bool sound;
    int quality;
    char name[64];
    char notes[256];
    float progress;
    int theme;
    bool running;
} demo_state;

static demo_state g_state;

static void on_init(nv_app *app, void *ud) {
    (void)app;
    demo_state *s = (demo_state *)ud;
    memset(s, 0, sizeof(*s));
    s->volume = 65.0f;
    s->quality = 2;
    s->running = true;
    strcpy(s->name, "operator");
    nv_log_info("counter demo initialized");
}

static void on_event(nv_app *app, const nv_event *ev, void *ud) {
    demo_state *s = (demo_state *)ud;
    if (ev->type == NV_EVENT_KEY_DOWN && ev->data.key.key == NV_KEY_ESCAPE) {
        nv_app_quit(app);
    }
    if (ev->type == NV_EVENT_KEY_DOWN && ev->data.key.key == NV_KEY_Q && nv_app_input(app)->key_down[NV_KEY_CTRL]) {
        nv_app_quit(app);
    }
    if (ev->type == NV_EVENT_WINDOW_CLOSE) {
        nv_app_quit(app);
    }
    (void)s;
}

static void on_frame(nv_app *app, void *ud) {
    demo_state *s = (demo_state *)ud;
    nv_ui *ui = nv_app_ui(app);
    nv_canvas *canvas = nv_app_canvas(app);
    const nv_ui_style *style = nv_ui_style_get(ui);

    nv_canvas_clear(canvas, style->window_bg);
    nv_ui_begin_window(ui, nv_rect_make(0, 0, (float)canvas->width, (float)canvas->height));

    nv_ui_title(ui, "Neutrino Counter");
    nv_ui_label_colored(ui, "A native C alternative to Electron", style->text_dim);
    nv_ui_separator(ui);

    nv_ui_begin_row(ui, 0);
    if (nv_ui_button(ui, "+1")) s->clicks++;
    if (nv_ui_button(ui, "-1")) s->clicks--;
    if (nv_ui_button(ui, "Reset")) s->clicks = 0;
    nv_ui_end_row(ui);

    char buf[128];
    snprintf(buf, sizeof(buf), "Count: %d", s->clicks);
    nv_ui_title(ui, buf);

    nv_ui_begin_panel(ui, "Settings", nv_rect_make(24, nv_ui_cursor(ui).y + 8.0f,
                                                    (float)canvas->width - 48.0f, 300.0f));
    nv_ui_checkbox(ui, "Enable sound", &s->sound);
    nv_ui_slider_float(ui, "Volume", &s->volume, 0.0f, 100.0f, "%.0f");
    nv_ui_slider_int(ui, "Quality", &s->quality, 0, 4);
    nv_ui_input_text(ui, "Display name", s->name, (int)sizeof(s->name));
    nv_ui_input_multiline(ui, "Notes", s->notes, (int)sizeof(s->notes), 90.0f);

    const char *qualities[] = {"Low", "Medium", "High", "Ultra", "Insane"};
    int q = s->quality;
    nv_ui_begin_row(ui, 0);
    int i;
    for (i = 0; i < 5; i++) {
        if (nv_ui_radio(ui, "Quality", &q, i)) {
            s->quality = i;
        }
    }
    nv_ui_end_row(ui);
    (void)qualities;

    nv_ui_progress(ui, "Progress", s->progress);
    if (nv_ui_button(ui, "Advance")) {
        s->progress += 0.1f;
        if (s->progress > 1.0f) s->progress = 0.0f;
    }
    nv_ui_end_panel(ui);

    float panel_y = nv_ui_cursor(ui).y + 4.0f;
    nv_ui_begin_panel(ui, "Status", nv_rect_make(24, panel_y,
                                                  (float)canvas->width - 48.0f, 150.0f));
    snprintf(buf, sizeof(buf), "FPS: %.1f  |  Frame: %llu  |  Elapsed: %.1fs",
             (double)nv_app_fps(app),
             (unsigned long long)nv_app_frame_count(app),
             nv_app_elapsed(app));
    nv_ui_label(ui, buf);
    snprintf(buf, sizeof(buf), "Hello, %s! Sound %s at %.0f%%.",
             s->name, s->sound ? "on" : "off", (double)s->volume);
    nv_ui_label(ui, buf);
    nv_ui_label_colored(ui, "Press Escape or Ctrl+Q to quit", style->text_dim);
    nv_ui_end_panel(ui);

    nv_ui_end_window(ui);
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    nv_app_desc desc = nv_app_desc_default();
    desc.title = "Neutrino - Counter";
    desc.width = 720;
    desc.height = 860;

    nv_app *app = nv_app_create(&desc);
    if (!app) {
        fprintf(stderr, "failed to create app\n");
        return 1;
    }
    nv_app_set_init(app, on_init, &g_state);
    nv_app_set_event(app, on_event, &g_state);
    nv_app_set_frame(app, on_frame, &g_state);
    int rc = nv_app_run(app);
    nv_app_destroy(app);
    return rc;
}
