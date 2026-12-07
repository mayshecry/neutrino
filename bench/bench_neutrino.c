#include "neutrino/neutrino.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

typedef struct bench_state {
    uint64_t startup_ns;
    uint64_t first_frame_ns;
    uint64_t frame_times[256];
    int frame_count;
    int warmup;
    double total_frame_ms;
    int measured;
    bool quit_after;
    int quit_frames;
    nv_canvas *offscreen;
} bench_state;

static bench_state g_bench;

static double ns_to_ms(uint64_t ns) {
    return (double)ns / 1e6;
}

static uint64_t rss_bytes(void) {
    FILE *f = fopen("/proc/self/status", "r");
    if (!f) return 0;
    char line[256];
    uint64_t kb = 0;
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "VmRSS:", 6) == 0) {
            kb = strtoull(line + 6, NULL, 10);
            break;
        }
    }
    fclose(f);
    return kb * 1024;
}

static void bench_canvas_ops(int width, int height, int iterations) {
    nv_canvas *c = nv_canvas_create(width, height);
    nv_font *font = nv_font_default(16.0f);
    char text[64];
    int i;
    uint64_t start = nv_time_ns();
    for (i = 0; i < iterations; i++) {
        nv_canvas_clear(c, NV_RGB(18, 18, 24));
        int j;
        for (j = 0; j < 200; j++) {
            float x = (float)((j * 37 + i * 13) % (width - 40));
            float y = (float)((j * 53 + i * 7) % (height - 40));
            nv_canvas_fill_round_rect(c, nv_rect_make(x, y, 60, 28), 6.0f,
                                      NV_RGBA((uint8_t)(j * 13), (uint8_t)(j * 7), (uint8_t)(j * 29), 255));
        }
        for (j = 0; j < 100; j++) {
            nv_canvas_draw_line(c, 0, (float)j, (float)width, (float)(j * 2), 1.5f, NV_RGB(88, 132, 255));
        }
        snprintf(text, sizeof(text), "frame %d widgets %d", i, 300);
        for (j = 0; j < 20; j++) {
            nv_canvas_draw_text(c, font, (float)(10 + j * 30), (float)(10 + (j % 10) * 20), text, NV_RGB(230, 230, 235));
        }
        nv_canvas_fill_circle(c, (float)(width / 2), (float)(height / 2), 40.0f, NV_RGBA(255, 128, 0, 180));
    }
    uint64_t elapsed = nv_time_ns() - start;
    double ms = ns_to_ms(elapsed) / iterations;
    nv_mem_stats mem;
    nv_mem_stats_get(&mem);
    printf("  %-34s %10.3f ms/frame  (%dx%d, %d iters)\n",
           "canvas raster ops", ms, width, height, iterations);
    printf("  %-34s %10llu B\n", "live allocations", (unsigned long long)mem.live_bytes);
    nv_font_destroy(font);
    nv_canvas_destroy(c);
}

static void bench_text(int iterations) {
    nv_canvas *c = nv_canvas_create(1280, 720);
    nv_font *font = nv_font_default(16.0f);
    const char *samples[] = {
        "The quick brown fox jumps over the lazy dog",
        "Neutrino: native desktop UI in pure C11",
        "frame budget 16.666 ms at 60 fps",
        "abcdefghijklmnopqrstuvwxyz 0123456789"
    };
    int i;
    uint64_t start = nv_time_ns();
    for (i = 0; i < iterations; i++) {
        nv_canvas_clear(c, NV_RGB(0, 0, 0));
        int j;
        for (j = 0; j < 80; j++) {
            nv_canvas_draw_text(c, font, (float)(j % 8 * 150), (float)(j / 8 * 24),
                                samples[j % 4], NV_RGB(255, 255, 255));
        }
    }
    uint64_t elapsed = nv_time_ns() - start;
    printf("  %-34s %10.3f ms/frame  (80 strings/frame)\n",
           "text rasterization", ns_to_ms(elapsed) / iterations);
    nv_font_destroy(font);
    nv_canvas_destroy(c);
}

static void bench_ui_frame(int iterations) {
    nv_canvas *c = nv_canvas_create(1280, 720);
    nv_input input;
    memset(&input, 0, sizeof(input));
    nv_ui_style style = nv_ui_style_default_dark();
    nv_ui *ui = nv_ui_create(c, &input, &style);
    float v = 0.5f;
    bool b = true;
    char buf[64] = "hello";
    int i;
    uint64_t start = nv_time_ns();
    for (i = 0; i < iterations; i++) {
        nv_canvas_clear(c, style.window_bg);
        nv_ui_begin_frame(ui);
        nv_ui_begin_window(ui, nv_rect_make(0, 0, 1280, 720));
        nv_ui_title(ui, "Benchmark Panel");
        int j;
        for (j = 0; j < 20; j++) {
            nv_ui_begin_row(ui, 0);
            nv_ui_button(ui, "A");
            nv_ui_button(ui, "B");
            nv_ui_checkbox(ui, "flag", &b);
            nv_ui_end_row(ui);
            nv_ui_slider_float(ui, "value", &v, 0.0f, 1.0f, "%.2f");
            nv_ui_label(ui, "status line for layout cost");
        }
        nv_ui_input_text(ui, "field", buf, (int)sizeof(buf));
        nv_ui_end_window(ui);
        nv_ui_end_frame(ui);
    }
    uint64_t elapsed = nv_time_ns() - start;
    printf("  %-34s %10.3f ms/frame  (~100 widgets)\n",
           "immediate-mode UI build", ns_to_ms(elapsed) / iterations);
    nv_ui_destroy(ui);
    nv_canvas_destroy(c);
}

static void bench_event_queue(int iterations) {
    nv_event_queue q;
    nv_event_queue_init(&q);
    nv_event ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = NV_EVENT_MOUSE_MOVE;
    int i;
    uint64_t start = nv_time_ns();
    int pushed = 0;
    for (i = 0; i < iterations; i++) {
        ev.data.motion.x = i & 1023;
        ev.data.motion.y = (i >> 10) & 1023;
        if (nv_event_queue_push(&q, &ev)) pushed++;
        if (q.count > 128) {
            nv_event out;
            while (nv_event_queue_pop(&q, &out)) {}
        }
    }
    uint64_t elapsed = nv_time_ns() - start;
    double per_op = (double)elapsed / (double)iterations;
    printf("  %-34s %10.1f ns/op  (%d pushes)\n", "event queue push/pop", per_op, pushed);
}

static void on_frame(nv_app *app, void *ud) {
    bench_state *b = (bench_state *)ud;
    uint64_t now = nv_time_ns();

    if (b->frame_count == 0) {
        b->first_frame_ns = now;
        printf("  %-34s %10.3f ms\n", "create -> first frame",
               ns_to_ms(b->first_frame_ns - b->startup_ns));
    }

    nv_ui *ui = nv_app_ui(app);
    nv_canvas *canvas = nv_app_canvas(app);
    const nv_ui_style *style = nv_ui_style_get(ui);
    nv_canvas_clear(canvas, style->window_bg);
    nv_ui_begin_window(ui, nv_rect_make(0, 0, (float)canvas->width, (float)canvas->height));
    nv_ui_title(ui, "Neutrino Benchmark");
    nv_ui_label(ui, "Rendering benchmark frames...");
    nv_ui_end_window(ui);

    if (b->frame_count >= 1 && b->frame_count <= (int)(sizeof(b->frame_times) / sizeof(b->frame_times[0]))) {
        uint64_t frame_start = b->first_frame_ns;
        (void)frame_start;
        static uint64_t prev = 0;
        if (prev) {
            b->frame_times[b->frame_count - 1] = now - prev;
            b->total_frame_ms += ns_to_ms(now - prev);
            b->measured++;
        }
        prev = now;
    }

    b->frame_count++;
    if (b->quit_after && b->frame_count >= b->quit_frames) {
        nv_app_quit(app);
    }
}

int main(int argc, char **argv) {
    int quit_frames = 120;
    int i;
    setvbuf(stdout, NULL, _IONBF, 0);
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--frames") && i + 1 < argc) {
            quit_frames = atoi(argv[++i]);
        }
    }

    printf("neutrino %s benchmark\n", nv_version_string());
    printf("=============================================\n");

    nv_mem_stats_reset();

    printf("\n[1] micro benchmarks (offscreen, no window)\n");
    bench_canvas_ops(1280, 720, 30);
    bench_text(30);
    bench_ui_frame(30);
    bench_event_queue(200000);

    printf("\n[2] full application pipeline (X11 window)\n");
    g_bench.startup_ns = nv_time_ns();
    g_bench.quit_after = true;
    g_bench.quit_frames = quit_frames;

    nv_app_desc desc = nv_app_desc_default();
    desc.title = "Neutrino Bench";
    desc.width = 1024;
    desc.height = 768;
    desc.config.target_fps = 0;
    desc.config.log_level = NV_LOG_WARN;

    nv_app *app = nv_app_create(&desc);
    if (!app) {
        fprintf(stderr, "failed to create app (is DISPLAY set?)\n");
        return 1;
    }
    nv_app_set_frame(app, on_frame, &g_bench);
    nv_app_run(app);

    if (g_bench.measured > 0) {
        double avg = g_bench.total_frame_ms / g_bench.measured;
        double max_ms = 0.0;
        for (i = 0; i < g_bench.measured; i++) {
            double ms = ns_to_ms(g_bench.frame_times[i]);
            if (ms > max_ms) max_ms = ms;
        }
        printf("  %-34s %10d frames\n", "frames measured", g_bench.measured);
        printf("  %-34s %10.3f ms  (%.0f fps uncapped)\n", "avg frame time", avg, avg > 0 ? 1000.0 / avg : 0.0);
        printf("  %-34s %10.3f ms\n", "max frame time", max_ms);
    }

    uint64_t rss = rss_bytes();
    printf("  %-34s %10.1f MB (VmRSS)\n", "process resident memory", (double)rss / (1024.0 * 1024.0));

    nv_app_destroy(app);

    nv_mem_stats mem;
    nv_mem_stats_get(&mem);
    printf("\n[3] allocator stats\n");
    printf("  %-34s %10llu\n", "allocations", (unsigned long long)mem.alloc_count);
    printf("  %-34s %10llu\n", "frees", (unsigned long long)mem.free_count);
    printf("  %-34s %10llu B\n", "peak live bytes", (unsigned long long)mem.peak_bytes);
    printf("  %-34s %10llu B\n", "final live bytes", (unsigned long long)mem.live_bytes);

    printf("\ndone\n");
    return 0;
}
