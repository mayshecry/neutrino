# Configuration

Created by **[@mayshecry](https://github.com/mayshecry)**

Neutrino is configurable at four levels: compile time, struct init, config file, and environment. Later levels override earlier ones for runtime settings.

## Compile-time flags

Define before including headers, or pass `-D` on the command line. All have defaults in `include/neutrino/nv_config.h`.

| Flag | Default | Effect |
|---|---|---|
| `NV_ENABLE_X11` | `1` | Build the X11 platform backend |
| `NV_ENABLE_X11_SHM` | `1` | Use MIT-SHM shared-memory presentation when available |
| `NV_ENABLE_TTF` | `1` | TrueType rendering via stb_truetype; `0` = built-in bitmap font only, smaller binary |
| `NV_MAX_WINDOWS` | `8` | Maximum simultaneous windows per platform |
| `NV_EVENT_QUEUE_SIZE` | `256` | Event ring buffer capacity (power of two recommended) |
| `NV_UI_ID_STACK_DEPTH` | `16` | Maximum nested panels/columns/rows |
| `NV_UI_CLIP_STACK_DEPTH` | `16` | Reserved clip nesting |
| `NV_DEFAULT_TARGET_FPS` | `60` | Fallback frame cap when config leaves it at 0 |
| `NV_LOG_MIN_LEVEL` | `NV_LOG_TRACE` | Compile-time log floor; messages below this are compiled out of the hot path |

Minimal embedded build:

```bash
cc -std=c11 -O2 -DNV_ENABLE_TTF=0 -DNV_ENABLE_X11_SHM=0 \
   -Iinclude app.c build/libneutrino.a -lX11 -lm -o app
```

## Struct configuration

`nv_config` (see `nv_config.h`) carries all runtime options:

```c
nv_config cfg = nv_config_default();
cfg.title       = "My App";
cfg.width       = 1280;
cfg.height      = 720;
cfg.resizable   = true;
cfg.visible     = true;
cfg.target_fps  = 60;           /* 0 = as fast as possible, -1 = event-driven */
cfg.log_level   = NV_LOG_INFO;
cfg.font_path   = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
cfg.font_size   = 16.0f;
cfg.config_path = "myapp.ini";  /* loaded automatically at app create */
cfg.user_data   = &my_state;

nv_app_desc desc = nv_app_desc_default();
desc.config = cfg;
desc.title  = cfg.title;        /* window title used at creation */
desc.width  = cfg.width;
desc.height = cfg.height;
nv_app *app = nv_app_create(&desc);
```

Unknown keys passed to `nv_config_set` are stored in the `extra` key/value list and retrievable with `nv_config_get` — a built-in place for application preferences without touching the framework.

## Config file

INI-style: `key = value`, `#` or `;` comments, blank lines ignored.

```ini
title = My Application
width = 1280
height = 720
resizable = true
target_fps = 60
log_level = debug
font_path = /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf
font_size = 18
theme = dark
recent_files = /a.txt,/b.txt
```

```c
nv_config cfg = nv_config_default();
nv_config_load_file(&cfg, "myapp.ini");
```

Recognized keys map to `nv_config` fields: `title`, `width`, `height`, `resizable`, `visible`, `target_fps`, `log_level`, `font_path`, `font_size`, `config_path`. Everything else lands in `extra`.

Boolean values accept `1/0`, `true/false`, `yes/no`, `on/off`. Log levels: `trace`, `debug`, `info`, `warn`, `error`, `off`.

Free owned strings when done:

```c
nv_config_free(&cfg);
```

## Environment variables

```c
nv_config_load_env(&cfg, "NEUTRINO");
```

Reads every `NEUTRINO_*` variable. Names are lowercased and underscores become hyphens:

| Variable | Maps to |
|---|---|
| `NEUTRINO_WIDTH=800` | `width = 800` |
| `NEUTRINO_HEIGHT=600` | `height = 600` |
| `NEUTRINO_TITLE="Hi"` | `title = "Hi"` |
| `NEUTRINO_TARGET_FPS=30` | `target_fps = 30` |
| `NEUTRINO_LOG_LEVEL=debug` | `log_level = debug` |
| `NEUTRINO_FONT_PATH=/f.ttf` | `font_path = /f.ttf` |
| `NEUTRINO_FONT_SIZE=20` | `font_size = 20` |
| `NEUTRINO_RESIZABLE=false` | `resizable = false` |

Unknown names become `extra` keys (e.g. `NEUTRINO_THEME=dark` → `theme = dark`).

`nv_app_create` automatically loads `config_path` (if set) and then environment overrides, so precedence is:

```
defaults  <  struct fields  <  config file  <  environment
```

## Custom allocators

```c
static void *my_alloc(size_t size, void *ud) { ... }
static void *my_realloc(void *p, size_t old, size_t nw, void *ud) { ... }
static void my_free(void *p, void *ud) { ... }

nv_config cfg = nv_config_default();
cfg.allocator.alloc   = my_alloc;
cfg.allocator.realloc = my_realloc;
cfg.allocator.free    = my_free;
cfg.allocator.ud      = &arena_or_pool;
```

For frame-scoped or bulk work, the arena is available directly:

```c
nv_arena arena;
nv_arena_init(&arena, 64 * 1024, NULL);   /* NULL = default malloc */
void *p = nv_arena_alloc(&arena, 1024);
nv_arena_reset(&arena);                   /* keep blocks, rewind bump pointer */
nv_arena_destroy(&arena);
```

## Logging

```c
nv_log_set_level(NV_LOG_DEBUG);
nv_log_info("listening on port %d", 8080);
nv_log_warn("font fallback in use");
nv_log_error("cannot open display");
nv_log_set_file(my_file);                 /* default: stderr */
```

Levels: `NV_LOG_TRACE`, `NV_LOG_DEBUG`, `NV_LOG_INFO`, `NV_LOG_WARN`, `NV_LOG_ERROR`, `NV_LOG_OFF`.

## Frame rate modes

| `target_fps` | Behavior |
|---|---|
| `> 0` | Sleep the remainder of `1/fps` each frame (power-friendly pacing) |
| `0` | Uncapped — render as fast as the machine allows (benchmarks, games) |
| `< 0` | Event-driven — render only when `nv_app_request_frame()` is called |

```c
nv_app_set_frame_rate(app, 144);
nv_app_request_frame(app);   /* wake one frame in event-driven mode */
```

## Style customization

Every visual constant lives in `nv_ui_style`:

```c
nv_ui_style st = nv_ui_style_default_dark();   /* or _default_light */
st.accent        = NV_RGB(255, 120, 40);
st.corner_radius = 10.0f;
st.item_spacing  = 12.0f;
st.font_size     = 18.0f;
nv_ui_set_style(nv_app_ui(app), &st);
```

Colors are packed `0xAARRGGBB` `uint32_t` with helpers `NV_RGB`, `NV_RGBA`, `NV_COLOR_R/G/B/A`.

## Feature checklist for porting/customizing

- [ ] Different window system → implement `nv_platform` functions for your OS
- [ ] GPU backend → draw in `nv_canvas` (software) or intercept present
- [ ] Different text engine → replace `nv_font_*` internals in `nv_render.c`
- [ ] Custom widget → compose existing widgets or draw primitives + hit-test with `nv_ui_item_*`
- [ ] Theming engine → populate `nv_ui_style` from your own theme file
- [ ] Embedded/no filesystem → set flags `-DNV_ENABLE_TTF=0`, skip `nv_config_load_file`
