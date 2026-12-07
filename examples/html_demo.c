#include "neutrino/neutrino.h"

#include <stdio.h>
#include <string.h>

static const char *PAGE_HTML =
"<!DOCTYPE html>\n"
"<html>\n"
"<body style=\"background:#0e0f14; margin:0; padding:0;\">\n"
"  <div id=\"app\" style=\"display:flex; flex-direction:column; height:100%;\">\n"
"    <header id=\"top\" style=\"display:flex; align-items:center; justify-content:space-between; "
"padding:14px 20px; background:#161822; border-bottom:1px solid #2a2e3d;\">\n"
"      <div style=\"display:flex; align-items:center; gap:12px;\">\n"
"        <span style=\"font-size:20px; font-weight:bold; color:#7c9cff;\">Neutrino</span>\n"
"        <span id=\"subtitle\" style=\"color:#8b90a5; font-size:13px;\">HTML + CSS → native C</span>\n"
"      </div>\n"
"      <button id=\"action_btn\" data-action=\"greet\" style=\"background:#3d5afe; color:#ffffff; "
"padding:8px 16px; border-radius:8px; font-size:13px;\">Say hello</button>\n"
"    </header>\n"
"    <main style=\"display:flex; flex:1; gap:16px; padding:16px; overflow:hidden;\">\n"
"      <section id=\"sidebar\" style=\"width:220px; background:#161822; border-radius:12px; "
"padding:16px; border:1px solid #2a2e3d;\">\n"
"        <h2 style=\"font-size:15px; color:#e8eaf0; margin:0 0 12px 0;\">Panels</h2>\n"
"        <div class=\"nav-item\" id=\"nav1\" style=\"padding:10px 12px; border-radius:8px; "
"background:#1e2130; color:#c5c9d9; margin-bottom:6px; font-size:13px;\">Dashboard</div>\n"
"        <div class=\"nav-item\" id=\"nav2\" style=\"padding:10px 12px; border-radius:8px; "
"color:#8b90a5; margin-bottom:6px; font-size:13px;\">Library</div>\n"
"        <div class=\"nav-item\" id=\"nav3\" style=\"padding:10px 12px; border-radius:8px; "
"color:#8b90a5; font-size:13px;\">Settings</div>\n"
"      </section>\n"
"      <section id=\"content\" style=\"flex:1; background:#161822; border-radius:12px; "
"padding:20px; border:1px solid #2a2e3d;\">\n"
"        <h1 id=\"title\" style=\"font-size:26px; color:#f2f3f8; margin:0 0 8px 0;\">Pure C GUI</h1>\n"
"        <p id=\"body\" style=\"color:#9aa0b5; font-size:14px; line-height:1.55; margin:0 0 16px 0;\">\n"
"          This page is authored as HTML and CSS, laid out by Neutrino's software engine, "
"and can be emitted as equivalent C calls with one function.\n"
"        </p>\n"
"        <div style=\"display:flex; gap:12px;\">\n"
"          <div style=\"flex:1; background:#1e2130; border-radius:10px; padding:14px; "
"border:1px solid #2a2e3d;\">\n"
"            <div style=\"color:#8b90a5; font-size:12px; margin-bottom:6px;\">Binary</div>\n"
"            <div style=\"color:#7c9cff; font-size:22px; font-weight:bold;\">~140 KB</div>\n"
"          </div>\n"
"          <div style=\"flex:1; background:#1e2130; border-radius:10px; padding:14px; "
"border:1px solid #2a2e3d;\">\n"
"            <div style=\"color:#8b90a5; font-size:12px; margin-bottom:6px;\">First frame</div>\n"
"            <div style=\"color:#69f0ae; font-size:22px; font-weight:bold;\">1.2 ms</div>\n"
"          </div>\n"
"          <div style=\"flex:1; background:#1e2130; border-radius:10px; padding:14px; "
"border:1px solid #2a2e3d;\">\n"
"            <div style=\"color:#8b90a5; font-size:12px; margin-bottom:6px;\">RAM</div>\n"
"            <div style=\"color:#ffd54f; font-size:22px; font-weight:bold;\">10 MB</div>\n"
"          </div>\n"
"        </div>\n"
"        <div id=\"status\" style=\"margin-top:16px; padding:10px 12px; border-radius:8px; "
"background:#1a2332; color:#8ecbff; font-size:13px;\">Ready — click Say hello</div>\n"
"      </section>\n"
"    </main>\n"
"  </div>\n"
"</body>\n"
"</html>\n";

static const char *PAGE_CSS =
".nav-item:hover { background: #252a3d; color: #e8eaf0; }\n"
"#action_btn:hover { background: #536dfe; }\n";

typedef struct demo_state {
    nv_html *doc;
    int greet_count;
} demo_state;

static void on_event(nv_app *app, const nv_event *ev, void *ud) {
    (void)ud;
    if (ev->type == NV_EVENT_WINDOW_CLOSE ||
        (ev->type == NV_EVENT_KEY_DOWN && ev->data.key.key == NV_KEY_ESCAPE)) {
        nv_app_quit(app);
    }
}

static void on_frame(nv_app *app, void *ud) {
    demo_state *st = (demo_state *)ud;
    nv_canvas *canvas = nv_app_canvas(app);
    nv_input *input = nv_app_input(app);

    nv_canvas_clear(canvas, NV_RGB(14, 15, 20));
    const char *action = nv_html_frame(st->doc, canvas, input);
    if (action && strcmp(action, "greet") == 0) {
        st->greet_count++;
        char buf[128];
        snprintf(buf, sizeof(buf), "Hello from action #%d — HTML event wired to C.", st->greet_count);
        nv_html_set_text(st->doc, "status", buf);
    }
}

int main(int argc, char **argv) {
    nv_app_desc desc = nv_app_desc_default();
    desc.title = "Neutrino HTML/CSS";
    desc.width = 960;
    desc.height = 640;

    nv_html *doc = nv_html_parse(PAGE_HTML, PAGE_CSS);
    if (!doc) {
        fprintf(stderr, "failed to parse html\n");
        return 1;
    }
    nv_html_set_font(doc, "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");

    if (argc > 1 && strcmp(argv[1], "--emit-c") == 0) {
        nv_html_layout(doc, 960, 640);
        FILE *out = fopen("build/generated_ui.c", "w");
        if (out) {
            fputs("#include \"neutrino/neutrino.h\"\n\n", out);
            nv_html_write_c(doc, out);
            fclose(out);
            printf("wrote build/generated_ui.c\n");
        }
        nv_html_destroy(doc);
        return 0;
    }

    demo_state st;
    st.doc = doc;
    st.greet_count = 0;

    nv_app *app = nv_app_create(&desc);
    if (!app) {
        nv_html_destroy(doc);
        return 1;
    }
    nv_app_set_event(app, on_event, NULL);
    nv_app_set_frame(app, on_frame, &st);
    int rc = nv_app_run(app);
    nv_app_destroy(app);
    nv_html_destroy(doc);
    return rc;
}
