# HTML + CSS layer

Neutrino can author UIs as HTML and CSS and render them through the same software engine used by the immediate-mode C API. The same document can be emitted as equivalent C draw calls.

## Why

- Prototypes in markup, ship in pure C
- Styling without recompiling layout logic
- One `nv_html_write_c()` step when you want the C form

## Quick start

```c
#include "neutrino/neutrino.h"

const char *html =
  "<body style=\"background:#0e0f14; padding:16px; color:#e8eaf0;\">"
  "  <h1 id=\"title\">Hello</h1>"
  "  <button data-action=\"go\">Go</button>"
  "</body>";

const char *css =
  "h1 { color: #7c9cff; font-size: 28px; }\n"
  "button:hover { background: #536dfe; }\n";

nv_html *doc = nv_html_parse(html, css);
nv_html_set_font(doc, "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");

const char *action = nv_html_frame(doc, app->canvas, &app->input);
if (action && strcmp(action, "go") == 0) {
    nv_html_set_text(doc, "title", "Clicked");
}

nv_html_destroy(doc);
```

Load from disk instead:

```c
nv_html *doc = nv_html_load("ui/index.html", "ui/app.css");
```

## Pipeline

1. **Parse** HTML tags, attributes, inline `style=`, and a `<style>` sheet or separate CSS string
2. **Cascade** — specificity, source order, inline styles last
3. **Layout** — block flow, flexbox (`display:flex`, row/column, justify, align, gap, grow), text wrap
4. **Paint** — backgrounds, borders, rounded corners, text (bold via font cache), opacity, overflow clip
5. **Events** — hover styles (`:hover`), click → `data-action` / `onclick` string returned from `nv_html_update` / `nv_html_frame`

## Supported CSS

| Area | Properties |
|------|------------|
| Box | `display` (block, flex, inline, inline-block, none), `width`, `height`, `min-*`, `max-*` |
| Spacing | `margin`, `padding` (shorthand + per-side) |
| Flex | `flex-direction`, `justify-content`, `align-items`, `gap`, `flex` / `flex-grow` |
| Visual | `background`, `color`, `opacity`, `border`, `border-radius`, `overflow` |
| Text | `font-size`, `font-weight`, `line-height`, `text-align` |

Selectors: `tag`, `#id`, `.class`, `:hover`, descendant chains, comma lists.

Units: `px`, `%`, `em`, `rem`.

Named colors, `#rgb`, `#rrggbbaa`, `rgb()`, `rgba()`.

## Runtime API

| Call | Purpose |
|------|---------|
| `nv_html_parse` / `nv_html_load` | Build document |
| `nv_html_frame(doc, canvas, input)` | Layout if needed + events + paint; returns action string |
| `nv_html_layout` / `nv_html_paint` | Manual layout / paint |
| `nv_html_find(doc, "id")` | Query node |
| `nv_html_set_text` / `nv_html_set_class` | Mutate; sets dirty layout |
| `nv_html_get_attr` / `nv_html_get_text` | Read |
| `nv_html_rect` / `nv_html_color` / `nv_html_font_size` | Computed style / geometry |
| `nv_html_error` | Parse diagnostics |

## Emitting C

```c
nv_html_write_c(doc, stdout);
```

Writes a function that issues the same `nv_canvas_*` calls the painter would, using laid-out rectangles from the current layout pass. Run the demo with `--emit-c` to write `build/generated_ui.c`.

```bash
./bin/examples/html_demo --emit-c
```

## Example

`examples/html_demo.c` — sidebar, header button with `data-action`, stat cards, status line updated from C after an HTML-originated click.

```bash
make examples
./bin/examples/html_demo
```

## Limits

- No JavaScript engine; events are declarative (`data-action` strings)
- No external CSS/HTML fetch at runtime beyond `nv_html_load` file read
- Tables, grids, and positioned absolute layouts are not implemented
- Text measures with the same TTF path as the C API

## Relationship to C API

HTML is a front-end, not a replacement. You can mix:

```c
nv_html_frame(doc, app->canvas, &app->input);
nv_ui_begin(&app->input);
if (nv_ui_button("Export")) { /* immediate-mode widget on same canvas */ }
nv_ui_end(app->canvas);
```

Both share `nv_canvas`, fonts, and the event loop.
