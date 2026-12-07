# Getting started with Neutrino

Created by **[@mayshecry](https://github.com/mayshecry)**

## Requirements

- C11 compiler (gcc 9+, clang 10+)
- GNU make
- libX11 development headers (`libx11-dev` on Debian/Ubuntu)
- libXext development headers (`libxext-dev`) for MIT-SHM shared-memory presentation
- Optional: TrueType fonts on disk for text rendering (falls back to a built-in 8×8 bitmap font)

```bash
sudo apt-get install build-essential libx11-dev libxext-dev
```

## Building

```bash
cd neutrino
make            # library + examples + tests + benchmark
```

Artifacts land in `build/`:

```
build/libneutrino.a          static library
build/examples/hello         minimal demo
build/examples/counter       widget gallery
build/examples/dashboard     charts + telemetry layout
build/tests/test_*           unit tests
build/bench/bench_neutrino   benchmark suite
```

Useful targets:

```bash
make lib        # library only
make examples   # demos only
make tests      # test binaries only
make test       # build and run the test suite
make bench      # benchmark binary
make run        # run examples/hello
make clean      # remove build/
make install    # install headers + library to /usr/local
```

## Your first application

Create `app.c`:

```c
#include "neutrino/neutrino.h"
#include <stdio.h>

typedef struct {
    int clicks;
} state;

static void on_event(nv_app *app, const nv_event *ev, void *ud) {
    if (ev->type == NV_EVENT_WINDOW_CLOSE ||
        (ev->type == NV_EVENT_KEY_DOWN && ev->data.key.key == NV_KEY_ESCAPE)) {
        nv_app_quit(app);
    }
}

static void on_frame(nv_app *app, void *ud) {
    state *s = (state *)ud;
    nv_ui *ui = nv_app_ui(app);
    nv_canvas *c = nv_app_canvas(app);

    nv_canvas_clear(c, nv_ui_style_get(ui)->window_bg);
    nv_ui_begin_window(ui, nv_rect_make(0, 0, (float)c->width, (float)c->height));

    nv_ui_title(ui, "My First App");
    if (nv_ui_button(ui, "Click me")) {
        s->clicks++;
    }
    char buf[64];
    snprintf(buf, sizeof(buf), "Clicks: %d", s->clicks);
    nv_ui_label(ui, buf);

    nv_ui_end_window(ui);
}

int main(void) {
    state s = {0};
    nv_app_desc desc = nv_app_desc_default();
    desc.title = "My App";
    desc.width = 400;
    desc.height = 300;

    nv_app *app = nv_app_create(&desc);
    if (!app) return 1;

    nv_app_set_event(app, on_event, &s);
    nv_app_set_frame(app, on_frame, &s);

    int rc = nv_app_run(app);
    nv_app_destroy(app);
    return rc;
}
```

Build and run:

```bash
cc -std=c11 -O2 -Iinclude app.c build/libneutrino.a -lX11 -lXext -lm -o app
./app
```

Without a display (SSH, CI):

```bash
xvfb-run -a ./app
```

## The frame loop

`nv_app_run` drives everything:

1. Poll X11 events into a lock-free ring queue
2. Translate events into the `nv_input` snapshot (mouse, keys, text)
3. Call your `frame` callback
4. Present the framebuffer (MIT-SHM when available, `XPutImage` otherwise)
5. Sleep the remainder of the frame budget (`target_fps`)

Your `frame` callback draws a complete UI every iteration. Immediate mode means no widget trees to keep in sync — you declare what should exist this frame and the framework lays it out, hit-tests, and renders it.

## Event callback

The `event` callback receives the raw `nv_event` before UI hit-testing. Use it for:

- Window close / escape to quit
- Global shortcuts (`Ctrl+Q`)
- Mouse move tracking outside widgets
- Custom raw-input handling

```c
static void on_event(nv_app *app, const nv_event *ev, void *ud) {
    switch (ev->type) {
        case NV_EVENT_KEY_DOWN:
            if (ev->data.key.key == NV_KEY_S &&
                nv_app_input(app)->key_down[NV_KEY_CTRL]) {
                /* save */
            }
            break;
        case NV_EVENT_MOUSE_WHEEL:
            /* ev->data.wheel.dy */
            break;
        default: break;
    }
}
```

## Tests

```bash
make test
```

| Suite | Coverage |
|---|---|
| `test_core` | rectangles, hashing, arena allocator, memory stats, timing, log levels |
| `test_config` | defaults, key/value set-get, INI file loading, extra keys |
| `test_render` | canvas ops, clipping, alpha blending, rounded rects, lines, circles, fonts, wrapping, images, resize |
| `test_ui` | widget creation, layout flow, button click lifecycle, checkbox toggle, slider drag, text input editing, panels, id uniqueness, lists |

All tests run headless — no X server required for render/UI tests (they operate on offscreen canvases).

## Benchmark

```bash
make bench
xvfb-run -a ./build/bench/bench_neutrino --frames 180
```

Reports micro-benchmarks (raster ops, text, UI build, event queue), full-pipeline frame times, startup latency, RSS, and allocator statistics. See [performance.md](performance.md).

## Next steps

- [Architecture](architecture.md) — how the layers fit together
- [Configuration](configuration.md) — flags, files, env vars, allocators
- [API reference](api.md) — complete function listing
