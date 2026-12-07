# API reference

Created by **[@mayshecry](https://github.com/mayshecry)**

Umbrella header: `#include "neutrino/neutrino.h"`

Version macro: `NV_VERSION_STRING` ("0.1.0"), `nv_version_string()`.

---

## nv_core.h

### Types

```c
typedef uint32_t nv_color;               /* 0xAARRGGBB */
nv_color NV_RGB(r, g, b);
nv_color NV_RGBA(r, g, b, a);
uint8_t  NV_COLOR_R(c), NV_COLOR_G(c), NV_COLOR_B(c), NV_COLOR_A(c);

typedef struct nv_vec2 { float x, y; } nv_vec2;
typedef struct nv_rect { float x, y, w, h; } nv_rect;

typedef enum nv_log_level {
    NV_LOG_TRACE, NV_LOG_DEBUG, NV_LOG_INFO, NV_LOG_WARN, NV_LOG_ERROR, NV_LOG_OFF
} nv_log_level;

typedef struct nv_allocator {
    void *(*alloc)(size_t size, void *ud);
    void *(*realloc)(void *ptr, size_t old_size, size_t new_size, void *ud);
    void  (*free)(void *ptr, void *ud);
    void *ud;
} nv_allocator;

typedef struct nv_mem_stats {
    uint64_t alloc_count, free_count, live_bytes, peak_bytes;
} nv_mem_stats;

typedef struct nv_arena nv_arena;        /* bump allocator, opaque */
```

### Rectangles

```c
nv_rect  nv_rect_make(float x, float y, float w, float h);
bool     nv_rect_contains(nv_rect r, float x, float y);
nv_rect  nv_rect_intersect(nv_rect a, nv_rect b);
bool     nv_rect_empty(nv_rect r);
nv_rect  nv_rect_grow(nv_rect r, float amount);
```

### Hashing

```c
uint32_t nv_hash_u32(uint32_t seed, uint32_t value);
uint32_t nv_hash_bytes(uint32_t seed, const void *data, size_t len);
uint32_t nv_hash_str(uint32_t seed, const char *str);
```

FNV-1a based; used for widget IDs.

### Memory

```c
const nv_allocator *nv_default_allocator(void);
void *nv_alloc(size_t size);
void *nv_calloc(size_t count, size_t size);
void *nv_realloc(void *ptr, size_t old_size, size_t new_size);
void  nv_free(void *ptr, size_t size);
void  nv_mem_stats_get(nv_mem_stats *out);
void  nv_mem_stats_reset(void);

void  nv_arena_init(nv_arena *a, size_t block_size, const nv_allocator *alloc);
void *nv_arena_alloc(nv_arena *a, size_t size);
void *nv_arena_calloc(nv_arena *a, size_t size);
char *nv_arena_strdup(nv_arena *a, const char *str);
void  nv_arena_reset(nv_arena *a);
void  nv_arena_destroy(nv_arena *a);
```

### Logging

```c
void nv_log_set_level(nv_log_level level);
nv_log_level nv_log_get_level(void);
void nv_log_set_file(void *file);            /* FILE* */
void nv_log(nv_log_level level, const char *fmt, ...);
void nv_log_trace(const char *fmt, ...);
void nv_log_debug(const char *fmt, ...);
void nv_log_info(const char *fmt, ...);
void nv_log_warn(const char *fmt, ...);
void nv_log_error(const char *fmt, ...);
```

### Time

```c
uint64_t nv_time_ns(void);       /* CLOCK_MONOTONIC */
double   nv_time_seconds(void);
void     nv_sleep_ns(uint64_t ns);
```

---

## nv_config.h

```c
nv_config nv_config_default(void);
void      nv_config_apply_default_allocator(nv_config *c);
void      nv_config_free(nv_config *c);
bool      nv_config_load_file(nv_config *c, const char *path);
bool      nv_config_load_env(nv_config *c, const char *prefix);
bool      nv_config_set(nv_config *c, const char *key, const char *value);
const char *nv_config_get(const nv_config *c, const char *key);
void      nv_config_set_extra(nv_config *c, const char *key, const char *value);
const char *nv_config_get_extra(const nv_config *c, const char *key);
```

Fields of `nv_config`: `title`, `width`, `height`, `resizable`, `visible`, `target_fps`, `log_level`, `font_path`, `font_size`, `config_path`, `user_data`, `allocator`, `extra`, `extra_count`.

Compile-time knobs (`NV_ENABLE_TTF`, `NV_EVENT_QUEUE_SIZE`, …) are documented in [configuration.md](configuration.md).

---

## nv_event.h

### Keys and buttons

```c
typedef enum nv_key {
    NV_KEY_UNKNOWN = 0,
    NV_KEY_A … NV_KEY_Z,          /* 1–26 */
    NV_KEY_0 … NV_KEY_9,          /* 27–36 */
    NV_KEY_F1 … NV_KEY_F12,       /* 37–48 */
    NV_KEY_ESCAPE, NV_KEY_ENTER, NV_KEY_TAB, NV_KEY_BACKSPACE, NV_KEY_DELETE,
    NV_KEY_LEFT, NV_KEY_RIGHT, NV_KEY_UP, NV_KEY_DOWN,
    NV_KEY_HOME, NV_KEY_END, NV_KEY_PAGE_UP, NV_KEY_PAGE_DOWN, NV_KEY_INSERT,
    NV_KEY_SHIFT, NV_KEY_CTRL, NV_KEY_ALT, NV_KEY_SUPER,
    NV_KEY_SPACE, NV_KEY_MINUS, NV_KEY_EQUAL,
    NV_KEY_LEFT_BRACKET, NV_KEY_RIGHT_BRACKET, NV_KEY_SEMICOLON,
    NV_KEY_APOSTROPHE, NV_KEY_COMMA, NV_KEY_PERIOD, NV_KEY_SLASH,
    NV_KEY_BACKSLASH, NV_KEY_GRAVE,
    NV_KEY_COUNT
} nv_key;

typedef enum nv_mouse_button {
    NV_MOUSE_LEFT, NV_MOUSE_MIDDLE, NV_MOUSE_RIGHT, NV_MOUSE_BUTTON_COUNT
} nv_mouse_button;
```

### Events

```c
typedef enum nv_event_type {
    NV_EVENT_NONE, NV_EVENT_QUIT,
    NV_EVENT_KEY_DOWN, NV_EVENT_KEY_UP, NV_EVENT_TEXT,
    NV_EVENT_MOUSE_DOWN, NV_EVENT_MOUSE_UP, NV_EVENT_MOUSE_MOVE, NV_EVENT_MOUSE_WHEEL,
    NV_EVENT_WINDOW_RESIZE, NV_EVENT_WINDOW_EXPOSE,
    NV_EVENT_WINDOW_FOCUS, NV_EVENT_WINDOW_BLUR, NV_EVENT_WINDOW_CLOSE
} nv_event_type;
```

`nv_event` fields: `type`, `window`, union `data` with:

- `key.key`, `key.repeat`
- `text.text[32]`, `text.length` (UTF-8)
- `mouse.button`, `mouse.x`, `mouse.y`
- `motion.x`, `motion.y`, `motion.dx`, `motion.dy`
- `wheel.dx`, `wheel.dy`
- `resize.width`, `resize.height`

### Queue

```c
void nv_event_queue_init(nv_event_queue *q);
bool nv_event_queue_push(nv_event_queue *q, const nv_event *e);
bool nv_event_queue_pop(nv_event_queue *q, nv_event *out);
void nv_event_queue_clear(nv_event_queue *q);
```

### Input snapshot

```c
void nv_input_begin_frame(nv_input *in);   /* clears edge flags */
void nv_input_end_frame(nv_input *in);
bool nv_input_key_down(const nv_input *in, nv_key k);
bool nv_input_key_pressed(const nv_input *in, nv_key k);
bool nv_input_mouse_down(const nv_input *in, nv_mouse_button b);
bool nv_input_mouse_pressed(const nv_input *in, nv_mouse_button b);
bool nv_input_mouse_released(const nv_input *in, nv_mouse_button b);
```

---

## nv_platform.h

```c
nv_platform *nv_platform_create(const nv_config *cfg);
void         nv_platform_destroy(nv_platform *p);
const char  *nv_platform_name(const nv_platform *p);   /* "x11" */

nv_window *nv_window_create(nv_platform *p, const nv_window_desc *d);
void       nv_window_destroy(nv_platform *p, nv_window *w);
void       nv_window_show(nv_platform *p, nv_window *w);
void       nv_window_hide(nv_platform *p, nv_window *w);
void       nv_window_set_title(nv_platform *p, nv_window *w, const char *title);
void       nv_window_set_size(nv_platform *p, nv_window *w, int width, int height);
void       nv_window_size(const nv_platform *p, const nv_window *w, int *w_out, int *h_out);
void       nv_window_position(const nv_platform *p, const nv_window *w, int *x, int *y);
void      *nv_window_native_handle(nv_window *w);
uint32_t  *nv_window_framebuffer(nv_window *w, int *pitch_bytes);
void       nv_window_invalidate(nv_window *w);
void       nv_window_present(nv_platform *p, nv_window *w);

bool   nv_platform_poll(nv_platform *p, nv_event_queue *q);
void   nv_platform_wait(nv_platform *p, float seconds);
double nv_platform_now(nv_platform *p);
```

---

## nv_render.h

### Canvas

```c
nv_canvas *nv_canvas_create(int width, int height);
void       nv_canvas_destroy(nv_canvas *c);
void       nv_canvas_resize(nv_canvas *c, int width, int height);
void       nv_canvas_set_clip(nv_canvas *c, nv_rect clip);
void       nv_canvas_reset_clip(nv_canvas *c);
nv_rect    nv_canvas_clip(const nv_canvas *c);
```

### Primitives

```c
void nv_canvas_clear(nv_canvas *c, nv_color color);
void nv_canvas_fill_rect(nv_canvas *c, nv_rect r, nv_color color);
void nv_canvas_fill_round_rect(nv_canvas *c, nv_rect r, float radius, nv_color color);
void nv_canvas_stroke_rect(nv_canvas *c, nv_rect r, float thickness, nv_color color);
void nv_canvas_stroke_round_rect(nv_canvas *c, nv_rect r, float radius, float thickness, nv_color color);
void nv_canvas_draw_line(nv_canvas *c, float x0, float y0, float x1, float y1, float thickness, nv_color color);
void nv_canvas_fill_circle(nv_canvas *c, float cx, float cy, float radius, nv_color color);
void nv_canvas_draw_image(nv_canvas *c, int x, int y,
                          const uint32_t *src, int src_w, int src_h,
                          int src_stride, float alpha);
```

### Fonts and text

```c
nv_font *nv_font_load(const char *path, float pixel_size);   /* TTF, falls back to builtin */
nv_font *nv_font_default(float pixel_size);                  /* built-in 8×8 */
void     nv_font_destroy(nv_font *font);
float    nv_font_size(const nv_font *font);
float    nv_font_line_height(const nv_font *font);
float    nv_font_ascent(const nv_font *font);
float    nv_font_descent(const nv_font *font);
float    nv_text_width(const nv_font *font, const char *text);
int      nv_text_glyphs(const nv_font *font, const char *text, int *out_widths, int max);

void nv_canvas_draw_text(nv_canvas *c, const nv_font *font,
                         float x, float y, const char *text, nv_color color);
void nv_canvas_draw_text_aligned(nv_canvas *c, const nv_font *font,
                                 nv_rect box, const char *text,
                                 nv_text_align align, nv_color color);
void nv_canvas_draw_text_wrapped(nv_canvas *c, const nv_font *font,
                                 nv_rect box, const char *text,
                                 nv_color color, int *out_height);
```

`nv_text_align`: `NV_TEXT_LEFT`, `NV_TEXT_CENTER`, `NV_TEXT_RIGHT`.

---

## nv_ui.h

### Styles

```c
nv_ui_style nv_ui_style_default_dark(void);
nv_ui_style nv_ui_style_default_light(void);
```

`nv_ui_style` fields: `window_bg`, `panel_bg`, `panel_border`, `text`, `text_dim`, `accent`, `accent_hover`, `accent_active`, `button_bg`, `button_hover`, `button_active`, `button_text`, `input_bg`, `input_border`, `input_focus`, `input_text`, `check_bg`, `check_on`, `slider_track`, `slider_fill`, `slider_knob`, `separator`, `title`, `padding`, `item_spacing`, `item_height`, `corner_radius`, `border_thickness`, `font_size`.

### Lifecycle

```c
nv_ui *nv_ui_create(nv_canvas *c, const nv_input *input, const nv_ui_style *style);
void   nv_ui_destroy(nv_ui *ui);
void   nv_ui_set_style(nv_ui *ui, const nv_ui_style *style);
const nv_ui_style *nv_ui_style_get(const nv_ui *ui);
void   nv_ui_set_font(nv_ui *ui, nv_font *font);   /* takes ownership */
nv_font *nv_ui_font(const nv_ui *ui);

void nv_ui_begin_frame(nv_ui *ui);
void nv_ui_end_frame(nv_ui *ui);
```

### Containers and layout

```c
void    nv_ui_begin_window(nv_ui *ui, nv_rect bounds);
void    nv_ui_end_window(nv_ui *ui);
void    nv_ui_begin_panel(nv_ui *ui, const char *title, nv_rect bounds);
void    nv_ui_end_panel(nv_ui *ui);
void    nv_ui_begin_column(nv_ui *ui, float width);
void    nv_ui_end_column(nv_ui *ui);
void    nv_ui_begin_row(nv_ui *ui, float height);
void    nv_ui_end_row(nv_ui *ui);

void    nv_ui_set_cursor(nv_ui *ui, float x, float y);
nv_vec2 nv_ui_cursor(const nv_ui *ui);
void    nv_ui_set_spacing(nv_ui *ui, float spacing);
void    nv_ui_set_padding(nv_ui *ui, float padding);
float   nv_ui_content_width(const nv_ui *ui);
```

### Widgets

All layout automatically: each widget consumes space from the cursor and advances it.

```c
void nv_ui_label(nv_ui *ui, const char *text);
void nv_ui_label_colored(nv_ui *ui, const char *text, nv_color color);
void nv_ui_title(nv_ui *ui, const char *text);
void nv_ui_separator(nv_ui *ui);
void nv_ui_spacer(nv_ui *ui, float height);

bool nv_ui_button(nv_ui *ui, const char *label);                    /* true on click */
bool nv_ui_button_colored(nv_ui *ui, const char *label,
                          nv_color bg, nv_color hover, nv_color text);

bool nv_ui_toggle(nv_ui *ui, const char *label, bool *value);
bool nv_ui_checkbox(nv_ui *ui, const char *label, bool *value);
bool nv_ui_radio(nv_ui *ui, const char *label, int *value, int option);

bool nv_ui_slider_float(nv_ui *ui, const char *label, float *value,
                        float min, float max, const char *format);
bool nv_ui_slider_int(nv_ui *ui, const char *label, int *value,
                      int min, int max);
bool nv_ui_drag_float(nv_ui *ui, const char *label, float *value,
                      float speed, float min, float max, const char *format);

bool nv_ui_input_text(nv_ui *ui, const char *label, char *buffer, int capacity);
bool nv_ui_input_multiline(nv_ui *ui, const char *label, char *buffer,
                           int capacity, float height);              /* Ctrl+Enter newline */

bool nv_ui_progress(nv_ui *ui, const char *label, float fraction);   /* 0..1 */
bool nv_ui_selectable(nv_ui *ui, const char *label, bool selected);
int  nv_ui_list(nv_ui *ui, const char *const *items, int count, int selected);
float nv_ui_scrollbar(nv_ui *ui, float content_size, float view_size, float offset);
```

Return values: buttons/toggles/selectables return `true` on click; sliders/drag return `true` when the value changed; text inputs return `true` on Enter (submit); `label`/`title`/`separator`/`spacer`/`progress` return `false` (progress `fraction` is display-only unless you change the source yourself).

### IDs and hit-testing (custom widgets)

```c
uint32_t nv_ui_id(const char *str);
uint32_t nv_ui_id_stack_push(nv_ui *ui, uint32_t id);
void     nv_ui_id_stack_pop(nv_ui *ui);
bool     nv_ui_item_hovered(const nv_ui *ui, uint32_t id, nv_rect rect);
bool     nv_ui_item_active(const nv_ui *ui, uint32_t id);
bool     nv_ui_item_clicked(const nv_ui *ui, uint32_t id, nv_rect rect);
nv_rect  nv_ui_last_item_rect(const nv_ui *ui);
```

---

## nv_app.h

```c
nv_app_desc nv_app_desc_default(void);

nv_app *nv_app_create(const nv_app_desc *desc);
void    nv_app_destroy(nv_app *app);

void nv_app_set_init(nv_app *app, nv_app_init_fn fn, void *user_data);
void nv_app_set_event(nv_app *app, nv_app_event_fn fn, void *user_data);
void nv_app_set_frame(nv_app *app, nv_app_frame_fn fn, void *user_data);
void nv_app_set_shutdown(nv_app *app, nv_app_shutdown_fn fn, void *user_data);

int  nv_app_run(nv_app *app);
void nv_app_quit(nv_app *app);
bool nv_app_is_running(const nv_app *app);

nv_window     *nv_app_window(nv_app *app);
nv_canvas     *nv_app_canvas(nv_app *app);
nv_ui         *nv_app_ui(nv_app *app);
nv_font       *nv_app_font(nv_app *app);
nv_input      *nv_app_input(nv_app *app);
nv_platform   *nv_app_platform(nv_app *app);
const nv_config *nv_app_config(const nv_app *app);
void  nv_app_set_userdata(nv_app *app, void *user_data);
void *nv_app_userdata(nv_app *app);

void    nv_app_request_frame(nv_app *app);
double  nv_app_delta_time(const nv_app *app);
double  nv_app_elapsed(const nv_app *app);
uint64_t nv_app_frame_count(const nv_app *app);
float   nv_app_fps(const nv_app *app);
void    nv_app_set_frame_rate(nv_app *app, int fps);
int     nv_app_frame_rate(const nv_app *app);
```

Callback signatures:

```c
typedef void (*nv_app_init_fn)(nv_app *app, void *user_data);
typedef void (*nv_app_event_fn)(nv_app *app, const nv_event *event, void *user_data);
typedef void (*nv_app_frame_fn)(nv_app *app, void *user_data);
typedef void (*nv_app_shutdown_fn)(nv_app *app, void *user_data);
```
