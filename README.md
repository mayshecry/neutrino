# Neutrino

**A native desktop application framework in pure C — the Electron alternative that ships in kilobytes, not megabytes.**

Created by **[@mayshecry](https://github.com/mayshecry)**

```
Electron app on disk   ~150–300 MB
Neutrino app on disk   ~130 KB        (~1000× smaller)

Electron startup       1000–3000 ms
Neutrino startup       ~1 ms          (~1000× faster)

Electron idle RAM      80–120 MB
Neutrino idle RAM      ~3.5 MB        (~30× less)
```

Measured numbers and methodology: [docs/performance.md](docs/performance.md)

## Why Neutrino

Electron bundles a full Chromium browser and a Node.js runtime into every application. You ship a browser engine to draw a button. Neutrino takes the opposite approach:

- **Pure C11** — no runtime, no garbage collector, no VM. Ahead-of-time compiled machine code.
- **Zero dependencies beyond libX11** — the OS window system is the only thing you link against.
- **Software rasterizer** — predictable frame times, no GPU driver lottery, works everywhere X11 works (including headless Xvfb).
- **Immediate-mode UI** — buttons, sliders, inputs, panels, lists. State lives in your structs; the framework keeps none.
- **Full C customizability** — every style color, every spacing value, custom allocators, compile-time feature flags, runtime config files, environment overrides. Nothing is hard-coded.
- **Frame budget held** — 0.75 ms average frame at 1280×720 with a busy widget panel (uncapped 1300+ fps).

## Quick start

```bash
git clone https://github.com/mayshecry/neutrino
cd neutrino
make            # builds library, examples, tests, benchmark
make test       # runs the test suite
make run        # launches examples/hello
```

```c
#include "neutrino/neutrino.h"

static void on_event(nv_app *app, const nv_event *ev, void *ud) {
    if (ev->type == NV_EVENT_WINDOW_CLOSE ||
        (ev->type == NV_EVENT_KEY_DOWN && ev->data.key.key == NV_KEY_ESCAPE)) {
        nv_app_quit(app);
    }
}

static void on_frame(nv_app *app, void *ud) {
    nv_ui *ui = nv_app_ui(app);
    nv_canvas *c = nv_app_canvas(app);
    nv_canvas_clear(c, nv_ui_style_get(ui)->window_bg);
    nv_ui_begin_window(ui, nv_rect_make(0, 0, (float)c->width, (float)c->height));
    nv_ui_title(ui, "Hello, Neutrino!");
    if (nv_ui_button(ui, "Click me")) {
        nv_log_info("clicked");
    }
    nv_ui_end_window(ui);
}

int main(void) {
    nv_app_desc desc = nv_app_desc_default();
    desc.title = "My App";
    desc.width = 480;
    desc.height = 360;
    nv_app *app = nv_app_create(&desc);
    nv_app_set_event(app, on_event, NULL);
    nv_app_set_frame(app, on_frame, NULL);
    nv_app_run(app);
    nv_app_destroy(app);
    return 0;
}
```

Link with:

```bash
cc -O2 -Iinclude app.c build/libneutrino.a -lX11 -lXext -lm -o app
```

## Documentation

| Document | Contents |
|---|---|
| [Getting started](docs/getting-started.md) | Build, first app, examples, testing |
| [Architecture](docs/architecture.md) | Layer diagram, frame lifecycle, rendering pipeline |
| [Configuration](docs/configuration.md) | Compile-time flags, config files, environment variables, custom allocators |
| [API reference](docs/api.md) | Every public function and type |
| [Performance](docs/performance.md) | Benchmarks vs Electron, methodology, raw numbers |

## Examples

- `examples/hello.c` — minimal window with a button and a checkbox
- `examples/counter.c` — sliders, text inputs, radio buttons, progress bars, panels
- `examples/dashboard.c` — live charts, selectable lists, telemetry-style layout
- `examples/showcase.c` — polished music-app UI: gradients, glass cards, animated waveform & EQ, custom icons, now-playing panel

```bash
./build/examples/hello
./build/examples/counter
./build/examples/dashboard
./build/examples/showcase
```

Headless (CI / servers):

```bash
xvfb-run -a ./build/examples/dashboard
```

## Customization surface

Neutrino keeps the "configurability of C" at every layer:

1. **Compile-time** — `#define NV_ENABLE_TTF 0` strips TrueType support; `NV_EVENT_QUEUE_SIZE`, `NV_UI_ID_STACK_DEPTH`, `NV_DEFAULT_TARGET_FPS` and more are all overridable before include (see [configuration.md](docs/configuration.md)).
2. **Struct config** — `nv_config` fields for title, size, FPS cap, font path, log level, user data.
3. **Config file** — `key = value` INI-style files loaded with `nv_config_load_file`.
4. **Environment** — `NEUTRINO_WIDTH=800 ./app` via `nv_config_load_env`.
5. **Allocators** — plug your own `nv_allocator` into `nv_config`; arena allocator included.
6. **Styles** — every color, radius, spacing in `nv_ui_style`; dark and light presets provided.
7. **Events** — raw `nv_event` stream per frame; the UI layer is optional.

## License

MIT. See [LICENSE](LICENSE).

**Credit: [@mayshecry](https://github.com/mayshecry)**
