#include "neutrino/neutrino.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define HISTORY 120

typedef struct dash_state {
    float cpu_history[HISTORY];
    float mem_history[HISTORY];
    float cpu;
    float mem;
    float temp;
    int interval;
    bool dark;
    bool autoscroll;
    char host[64];
    int selected_log;
    int frames;
} dash_state;

static dash_state g_state;

static const char *log_lines[] = {
    "kernel: neutrino driver loaded",
    "net: link up 1000 Mbps",
    "auth: session opened for operator",
    "disk: trim completed on nvme0n1",
    "svc: telemetry batch flushed",
    "gpu: shader cache warmed (12 ms)",
    "app: frame budget held at 16.6 ms",
    "app: memory watermark 3.1 MB",
    "net: websocket reconnected",
    "kernel: thermal zone within limits"
};

static void push_sample(float *hist, float value) {
    memmove(hist, hist + 1, (HISTORY - 1) * sizeof(float));
    hist[HISTORY - 1] = value;
}

static void on_init(nv_app *app, void *ud) {
    dash_state *s = (dash_state *)ud;
    (void)app;
    int i;
    memset(s, 0, sizeof(*s));
    s->interval = 500;
    s->dark = true;
    s->autoscroll = true;
    strcpy(s->host, "edge-01.lan");
    for (i = 0; i < HISTORY; i++) {
        s->cpu_history[i] = 0.35f + 0.12f * sinf((float)i * 0.18f);
        s->mem_history[i] = 0.52f + 0.05f * cosf((float)i * 0.11f);
    }
    s->cpu = s->cpu_history[HISTORY - 1];
    s->mem = s->mem_history[HISTORY - 1];
    nv_log_info("dashboard ready host=%s", s->host);
}

static void on_event(nv_app *app, const nv_event *ev, void *ud) {
    dash_state *s = (dash_state *)ud;
    if (ev->type == NV_EVENT_WINDOW_CLOSE ||
        (ev->type == NV_EVENT_KEY_DOWN && ev->data.key.key == NV_KEY_ESCAPE)) {
        nv_app_quit(app);
    }
    if (ev->type == NV_EVENT_KEY_DOWN && ev->data.key.key == NV_KEY_D) {
        s->dark = !s->dark;
    }
}

static void draw_chart(nv_canvas *canvas, nv_rect box, const float *data, int count, nv_color color, nv_color grid) {
    int i;
    nv_canvas_fill_round_rect(canvas, box, 6.0f, NV_RGB(14, 14, 20));
    nv_canvas_stroke_round_rect(canvas, box, 6.0f, 1.0f, NV_RGB(40, 40, 52));

    for (i = 1; i < 4; i++) {
        float gy = box.y + box.h * ((float)i / 4.0f);
        nv_canvas_draw_line(canvas, box.x + 4.0f, gy, box.x + box.w - 4.0f, gy, 1.0f, grid);
    }

    float prev_x = box.x + 4.0f;
    float prev_y = box.y + box.h - data[0] * (box.h - 10.0f) - 5.0f;
    for (i = 1; i < count; i++) {
        float t = (float)i / (float)(count - 1);
        float x = box.x + 4.0f + t * (box.w - 8.0f);
        float y = box.y + box.h - data[i] * (box.h - 10.0f) - 5.0f;
        nv_canvas_draw_line(canvas, prev_x, prev_y, x, y, 2.0f, color);
        prev_x = x;
        prev_y = y;
    }
}

static void on_frame(nv_app *app, void *ud) {
    dash_state *s = (dash_state *)ud;
    nv_ui *ui = nv_app_ui(app);
    nv_canvas *canvas = nv_app_canvas(app);
    const nv_ui_style *style = nv_ui_style_get(ui);

    if (s->frames % 8 == 0) {
        float tick = (float)nv_app_frame_count(app) * 0.07f;
        s->cpu = 0.45f + 0.25f * sinf(tick) + 0.08f * sinf(tick * 3.7f);
        s->mem = 0.55f + 0.08f * cosf(tick * 0.6f);
        s->temp = 48.0f + 9.0f * sinf(tick * 0.35f);
        if (s->cpu < 0.02f) s->cpu = 0.02f;
        if (s->cpu > 0.98f) s->cpu = 0.98f;
        push_sample(s->cpu_history, s->cpu);
        push_sample(s->mem_history, s->mem);
    }
    s->frames++;

    nv_canvas_clear(canvas, style->window_bg);
    nv_ui_begin_window(ui, nv_rect_make(0, 0, (float)canvas->width, (float)canvas->height));

    nv_ui_begin_row(ui, 0);
    nv_ui_title(ui, "System Dashboard");
    nv_ui_end_row(ui);
    nv_ui_label_colored(ui, "Live telemetry - rendered by neutrino software rasterizer", style->text_dim);
    nv_ui_separator(ui);

    float w = (float)canvas->width;
    float left_w = w * 0.62f;
    float right_w = w - left_w - 48.0f;
    float top = nv_ui_cursor(ui).y;
    float chart_h = 150.0f;

    draw_chart(canvas, nv_rect_make(24.0f, top, left_w - 24.0f, chart_h),
               s->cpu_history, HISTORY, NV_RGB(88, 200, 140), NV_RGB(30, 34, 44));
    draw_chart(canvas, nv_rect_make(24.0f, top + chart_h + 16.0f, left_w - 24.0f, chart_h),
               s->mem_history, HISTORY, NV_RGB(88, 132, 255), NV_RGB(30, 34, 44));

    char buf[128];
    snprintf(buf, sizeof(buf), "CPU %.1f%%", (double)(s->cpu * 100.0f));
    nv_canvas_draw_text(canvas, nv_app_font(app), 34.0f, top + 8.0f, buf, NV_RGB(230, 230, 235));
    snprintf(buf, sizeof(buf), "MEM %.1f%%", (double)(s->mem * 100.0f));
    nv_canvas_draw_text(canvas, nv_app_font(app), 34.0f, top + chart_h + 24.0f, buf, NV_RGB(230, 230, 235));

    nv_ui_set_cursor(ui, left_w + 12.0f, top);

    nv_ui_begin_panel(ui, "Metrics", nv_rect_make(left_w + 12.0f, top, right_w - 12.0f, chart_h + 40.0f));
    snprintf(buf, sizeof(buf), "Temperature: %.1f C", (double)s->temp);
    nv_ui_label(ui, buf);
    snprintf(buf, sizeof(buf), "Uptime: %.1f s", nv_app_elapsed(app));
    nv_ui_label(ui, buf);
    snprintf(buf, sizeof(buf), "FPS: %.1f", (double)nv_app_fps(app));
    nv_ui_label(ui, buf);
    nv_ui_progress(ui, "CPU", s->cpu);
    nv_ui_progress(ui, "MEM", s->mem);
    nv_ui_end_panel(ui);

    float panel_top = top + chart_h * 2.0f + 32.0f;
    float panel_h = (float)canvas->height - panel_top - 24.0f;
    if (panel_h < 120.0f) panel_h = 120.0f;

    nv_ui_begin_panel(ui, "Controls", nv_rect_make(24.0f, panel_top, w * 0.45f - 24.0f, panel_h));
    nv_ui_input_text(ui, "Host", s->host, (int)sizeof(s->host));
    nv_ui_slider_int(ui, "Interval ms", &s->interval, 100, 2000);
    nv_ui_checkbox(ui, "Dark theme", &s->dark);
    nv_ui_checkbox(ui, "Autoscroll logs", &s->autoscroll);
    nv_ui_begin_row(ui, 0);
    if (nv_ui_button(ui, "Pause")) {
        nv_app_set_frame_rate(app, nv_app_frame_rate(app) == 60 ? 5 : 60);
    }
    if (nv_ui_button(ui, "Quit")) {
        nv_app_quit(app);
    }
    nv_ui_end_row(ui);
    nv_ui_end_panel(ui);

    nv_ui_begin_panel(ui, "Event Log", nv_rect_make(w * 0.45f + 12.0f, panel_top, w * 0.55f - 36.0f, panel_h));
    int sel = nv_ui_list(ui, log_lines, (int)(sizeof(log_lines) / sizeof(log_lines[0])), s->selected_log);
    s->selected_log = sel;
    nv_ui_end_panel(ui);

    nv_ui_end_window(ui);
}

static void on_shutdown(nv_app *app, void *ud) {
    (void)app;
    (void)ud;
    nv_log_info("dashboard shutdown clean");
}

int main(int argc, char **argv) {
    nv_app_desc desc = nv_app_desc_default();
    desc.title = "Neutrino - Dashboard";
    desc.width = 1180;
    desc.height = 820;
    desc.config.log_level = NV_LOG_INFO;

    int i;
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--light")) {
            g_state.dark = false;
        }
        if (!strcmp(argv[i], "--frames") && i + 1 < argc) {
            desc.config.target_fps = 0;
        }
    }

    nv_app *app = nv_app_create(&desc);
    if (!app) return 1;
    nv_app_set_init(app, on_init, &g_state);
    nv_app_set_event(app, on_event, &g_state);
    nv_app_set_frame(app, on_frame, &g_state);
    nv_app_set_shutdown(app, on_shutdown, &g_state);
    int rc = nv_app_run(app);
    nv_app_destroy(app);
    return rc;
}
