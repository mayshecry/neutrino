# Neutrino architecture

Created by **[@mayshecry](https://github.com/mayshecry)**

## Layer diagram

```
┌─────────────────────────────────────────────────────────┐
│  your application (examples/, your app.c)               │
│  frame callback · event callback · state structs        │
├─────────────────────────────────────────────────────────┤
│  nv_app  (src/nv_app.c)                                 │
│  lifecycle · frame loop · input snapshot · FPS pacing   │
├───────────────────────────┬─────────────────────────────┤
│  nv_ui  (src/nv_ui.c)    │  nv_render  (src/nv_render.c)│
│  immediate-mode widgets  │  software rasterizer         │
│  layout · hit-testing    │  rects · text · blend · clip │
│  style application       │  font atlas (TTF or bitmap)  │
├───────────────────────────┴─────────────────────────────┤
│  nv_event  (src/nv_event.c)                             │
│  lock-free ring queue · per-frame input snapshot        │
├─────────────────────────────────────────────────────────┤
│  nv_platform  (src/nv_platform_x11.c)                   │
│  X11 window · XImage/XShm framebuffer · event translation│
├─────────────────────────────────────────────────────────┤
│  nv_core + nv_config  (src/nv_core.c, src/nv_config.c)  │
│  allocator · arena · log · time · hash · config system  │
└─────────────────────────────────────────────────────────┘
```

Dependencies point downward only. `nv_ui` never talks to X11; `nv_platform` never knows what a button is. This is what makes the platform layer replaceable (Wayland, Win32, headless) without touching UI or rendering code.

## Frame lifecycle

```
nv_app_run()
  │
  ├─► frame_start = monotonic clock
  │
  ├─► nv_platform_poll()           X11 events → nv_event_queue
  │     │
  │     ├─► queue → input snapshot (mouse pos, key down/pressed, text)
  │     ├─► queue → resize → rebind canvas to new framebuffer
  │     └─► queue → your event callback (quit, shortcuts, raw events)
  │
  ├─► nv_ui_begin_frame()          reset hot/active ids, layout cursor
  │
  ├─► your frame callback
  │     │
  │     ├─► nv_canvas_clear()
  │     ├─► nv_ui_begin_window / panels / widgets…
  │     │     each widget:
  │     │       1. compute rect from layout cursor
  │     │       2. hit-test against input snapshot
  │     │       3. draw primitives into canvas
  │     │       4. advance cursor
  │     └─► nv_ui_end_window()
  │
  ├─► nv_ui_end_frame()            clear transient active state
  ├─► nv_window_present()          XShmPutImage or XPutImage
  └─► sleep(frame_budget − elapsed)     target_fps pacing
```

## Rendering pipeline

All drawing goes through `nv_canvas`, a flat `uint32_t` BGRA pixel buffer:

1. **Primitives** — `fill_rect`, `fill_round_rect` (signed-distance-field coverage for anti-aliased corners), `draw_line` (distance-to-segment), `fill_circle`, `stroke_*`.
2. **Clipping** — a clip rectangle intersected on every pixel write. Panels push a clip region; widgets inherit it.
3. **Blending** — source-over alpha for translucent fills; opaque fast path skips blending entirely.
4. **Text** — glyphs rasterized on demand into a 1024×1024 alpha atlas:
   - With `NV_ENABLE_TTF=1` (default): `stb_truetype` rasterizes any `.ttf` at the requested pixel size.
   - Fallback / `NV_ENABLE_TTF=0`: built-in public-domain 8×8 bitmap font, integer-scaled.
5. **Presentation** — the canvas *is* the window framebuffer (zero copy). On resize, the platform reallocates the `XImage`/SHM segment and the app rebinds the canvas pointer.

MIT-SHM (shared memory) is used when the extension is present, eliminating a copy between process and X server. Without it, the code falls back to `XPutImage`.

## Input model

Two representations per frame:

- **`nv_event` stream** — discrete events with timestamps of arrival, for your callback (key bindings, quit).
- **`nv_input` snapshot** — accumulated state for UI hit-testing:
  - `mouse_x/y`, `mouse_dx/dy` (delta this frame)
  - `mouse_down/pressed/released[3]` (edge-triggered flags cleared each frame)
  - `wheel_dx/dy`
  - `key_down/pressed/released[NV_KEY_COUNT]`
  - `text[32]` — UTF-8 bytes typed this frame (for text fields)

UI widgets only ever read the snapshot. That makes them trivially testable: tests fabricate an `nv_input`, call widget functions, and assert on return values — no X server needed.

## Immediate-mode UI

Unlike retained toolkits, Neutrino keeps no widget objects. Every frame:

```
begin_frame → [declare widgets] → end_frame
```

State that must persist (toggle values, slider positions, text buffers) lives in *your* variables — you pass pointers (`bool *`, `float *`, `char *`). The framework tracks only:

- `hot_id` — widget under the mouse
- `active_id` — widget capturing the mouse (drag)
- `focus_id` — widget receiving keyboard input
- id stack — FNV-1a hashes of panel titles/labels so duplicate labels in different panels stay distinct

This design means:

- Zero allocation per widget per frame
- No signal/slot wiring, no change notification machinery
- Full introspection — you can log, serialize, or diff your UI state because it is plain C data

## Memory

| Allocator | Lifetime | Use |
|---|---|---|
| `nv_alloc`/`nv_free` | process | framework objects (app, canvas, fonts, UI) |
| `nv_arena` | reset per scope | bulk transient allocations |
| stack | frame | widget layout, local buffers |

`nv_mem_stats` tracks live bytes, peak, and allocation counts. Benchmarks show the full app pipeline peaking around 5 MB of framework allocations with balanced alloc/free (51/51 in a typical run).

## Platform layer contract

`nv_platform` is a small vtable-shaped API (plain functions here, but the boundary is clean):

```
create/destroy platform
create/destroy/show/hide window
framebuffer pointer + pitch
invalidate + present
poll → event queue
wait(seconds) · now()
```

Adding a backend means implementing these against another window system. The X11 backend in `src/nv_platform_x11.c` is ~450 lines and serves as the reference implementation.
