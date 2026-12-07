#include "neutrino/neutrino.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define SONG_COUNT 6
#define EQ_BANDS 12
#define HISTORY 90

typedef struct song {
    const char *title;
    const char *artist;
    const char *album;
    float duration;
} song;

typedef struct showcase_state {
    song songs[SONG_COUNT];
    int current;
    float position;
    float volume;
    bool playing;
    bool shuffle;
    bool repeat;
    bool liked;
    int tab;
    float eq[EQ_BANDS];
    float eq_target[EQ_BANDS];
    float waveform[HISTORY];
    float spectrum[HISTORY];
    float pulse;
    float elapsed;
    float energy;
    char search[48];
    int hover_song;
    int clicked_song;
    float sidebar_hover;
    float tab_hover[3];
    float play_hover;
    float heart_hover;
} showcase_state;

static showcase_state g;

static const char *tab_names[] = {"Overview", "Library", "Radio"};

static const nv_color ACCENT = NV_RGB(124, 92, 255);
static const nv_color ACCENT2 = NV_RGB(64, 194, 255);
static const nv_color PINK = NV_RGB(255, 79, 150);
static const nv_color GREEN = NV_RGB(52, 224, 160);
static const nv_color BG_TOP = NV_RGB(10, 10, 16);
static const nv_color BG_BOT = NV_RGB(16, 14, 28);
static const nv_color CARD = NV_RGB(24, 23, 38);
static const nv_color CARD_HOVER = NV_RGB(32, 30, 50);
static const nv_color CARD_BORDER = NV_RGB(48, 46, 72);
static const nv_color TEXT = NV_RGB(235, 235, 245);
static const nv_color TEXT_DIM = NV_RGB(140, 138, 170);
static const nv_color TEXT_FAINT = NV_RGB(90, 88, 120);

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static float lerpf(float a, float b, float t) {
    return a + (b - a) * t;
}

static uint32_t lerp_color(uint32_t a, uint32_t b, float t) {
    t = clampf(t, 0.0f, 1.0f);
    uint32_t ar = NV_COLOR_R(a), ag = NV_COLOR_G(a), ab = NV_COLOR_B(a), aa = NV_COLOR_A(a);
    uint32_t br = NV_COLOR_R(b), bg = NV_COLOR_G(b), bb = NV_COLOR_B(b), ba = NV_COLOR_A(b);
    uint32_t r = (uint32_t)lerpf((float)ar, (float)br, t);
    uint32_t gch = (uint32_t)lerpf((float)ag, (float)bg, t);
    uint32_t bl = (uint32_t)lerpf((float)ab, (float)bb, t);
    uint32_t al = (uint32_t)lerpf((float)aa, (float)ba, t);
    return (al << 24) | (r << 16) | (gch << 8) | bl;
}

static char *fmt_time(float seconds, char *buf, int cap) {
    int s = (int)seconds;
    int m = s / 60;
    s = s % 60;
    snprintf(buf, (size_t)cap, "%d:%02d", m, s);
    return buf;
}

static void init_songs(void) {
    g.songs[0] = (song){"Neon Skyline", "Aurora Drift", "Midnight Protocol", 214};
    g.songs[1] = (song){"Glass Circuits", "Volt Runner", "Silicon Dreams", 187};
    g.songs[2] = (song){"Afterimage", "Lumen Field", "Photonic", 243};
    g.songs[3] = (song){"Static Bloom", "Kite & Ember", "Analog Garden", 198};
    g.songs[4] = (song){"Deep Field", "Orbital Kids", "Cosmic Radio", 265};
    g.songs[5] = (song){"Signal Fire", "North Array", "Beacon", 176};
    int i;
    for (i = 0; i < HISTORY; i++) {
        float t = (float)i;
        g.waveform[i] = 0.5f + 0.35f * sinf(t * 0.19f) * cosf(t * 0.07f);
        g.spectrum[i] = 0.3f + 0.3f * fabsf(sinf(t * 0.11f)) + 0.2f * fabsf(cosf(t * 0.31f));
    }
    for (i = 0; i < EQ_BANDS; i++) {
        g.eq[i] = 0.2f + 0.5f * fabsf(sinf((float)i * 0.7f));
        g.eq_target[i] = g.eq[i];
    }
}

static void on_init(nv_app *app, void *ud) {
    (void)app;
    (void)ud;
    memset(&g, 0, sizeof(g));
    init_songs();
    g.volume = 0.72f;
    g.playing = true;
    g.current = 0;
    g.position = 64.0f;
    nv_log_info("showcase ready");
}

static void on_event(nv_app *app, const nv_event *ev, void *ud) {
    (void)ud;
    if (ev->type == NV_EVENT_WINDOW_CLOSE ||
        (ev->type == NV_EVENT_KEY_DOWN && ev->data.key.key == NV_KEY_ESCAPE)) {
        nv_app_quit(app);
    }
    if (ev->type == NV_EVENT_KEY_DOWN && ev->data.key.key == NV_KEY_SPACE) {
        g.playing = !g.playing;
    }
}

static void draw_icon_play(nv_canvas *c, float cx, float cy, float s, nv_color col) {
    float h = s * 0.5f;
    float w = s * 0.44f;
    float x0 = cx - w * 0.35f;
    int i;
    int rows = (int)(h * 2.0f);
    if (rows < 1) rows = 1;
    for (i = 0; i < rows; i++) {
        float y = cy - h + (float)i;
        float t = (float)i / (float)rows;
        float half = w * (0.15f + 0.85f * t);
        if (t > 0.5f) half = w * (0.15f + 0.85f * (1.0f - t)) ;
        nv_canvas_fill_rect(c, nv_rect_make(x0, y, half + w * 0.85f * t, 1.3f), col);
    }
}

static void draw_icon_pause(nv_canvas *c, float cx, float cy, float s, nv_color col) {
    float h = s * 0.9f;
    float w = s * 0.16f;
    float gap = s * 0.14f;
    nv_canvas_fill_round_rect(c, nv_rect_make(cx - gap - w, cy - h * 0.5f, w, h), 2.0f, col);
    nv_canvas_fill_round_rect(c, nv_rect_make(cx + gap, cy - h * 0.5f, w, h), 2.0f, col);
}

static void draw_icon_prev(nv_canvas *c, float cx, float cy, float s, nv_color col) {
    float h = s * 0.7f;
    float w = s * 0.18f;
    nv_canvas_fill_round_rect(c, nv_rect_make(cx - s * 0.28f, cy - h * 0.5f, w, h), 2.0f, col);
    int i;
    for (i = 0; i < (int)(h * 0.55f); i++) {
        float y = cy - h * 0.275f + (float)i;
        float t = (float)i / (h * 0.55f);
        float half = h * 0.275f * (1.0f - t);
        nv_canvas_fill_rect(c, nv_rect_make(cx - s * 0.08f - half, y, half + 1.0f, 1.2f), col);
    }
}

static void draw_icon_next(nv_canvas *c, float cx, float cy, float s, nv_color col) {
    float h = s * 0.7f;
    float w = s * 0.18f;
    nv_canvas_fill_round_rect(c, nv_rect_make(cx + s * 0.10f, cy - h * 0.5f, w, h), 2.0f, col);
    int i;
    for (i = 0; i < (int)(h * 0.55f); i++) {
        float y = cy - h * 0.275f + (float)i;
        float t = (float)i / (h * 0.55f);
        float half = h * 0.275f * (1.0f - t);
        nv_canvas_fill_rect(c, nv_rect_make(cx - s * 0.10f, y, half + 1.0f, 1.2f), col);
    }
}

static void draw_icon_heart(nv_canvas *c, float cx, float cy, float s, bool filled, nv_color col) {
    float r = s * 0.22f;
    float off = r * 0.72f;
    nv_canvas_fill_circle(c, cx - off, cy - s * 0.08f, r, col);
    nv_canvas_fill_circle(c, cx + off, cy - s * 0.08f, r, col);
    int i;
    int h = (int)(s * 0.55f);
    for (i = 0; i < h; i++) {
        float t = (float)i / (float)h;
        float w = s * 0.52f * (1.0f - t * t);
        float y = cy - s * 0.02f + (float)i;
        nv_canvas_fill_rect(c, nv_rect_make(cx - w * 0.5f, y, w, 1.3f), col);
    }
    if (!filled) {
        (void)0;
    }
}

static void draw_icon_shuffle(nv_canvas *c, float cx, float cy, float s, nv_color col) {
    float t = s * 0.5f;
    nv_canvas_draw_line(c, cx - t, cy - t * 0.35f, cx - t * 0.1f, cy - t * 0.35f, 2.0f, col);
    nv_canvas_draw_line(c, cx + t * 0.1f, cy + t * 0.35f, cx + t, cy + t * 0.35f, 2.0f, col);
    nv_canvas_draw_line(c, cx - t, cy + t * 0.35f, cx - t * 0.1f, cy + t * 0.35f, 2.0f, col);
    nv_canvas_draw_line(c, cx + t * 0.1f, cy - t * 0.35f, cx + t, cy - t * 0.35f, 2.0f, col);
    nv_canvas_draw_line(c, cx - t * 0.1f, cy - t * 0.35f, cx + t * 0.1f, cy + t * 0.35f, 2.0f, col);
    int i;
    for (i = 0; i < 6; i++) {
        float a = -0.7f + (float)i * 0.28f;
        nv_canvas_fill_rect(c, nv_rect_make(cx + t * 0.72f + cosf(a) * 2.0f, cy - t * 0.35f - 3.0f + sinf(a) * 2.0f + (float)i, 5.0f, 5.0f), col);
        nv_canvas_fill_rect(c, nv_rect_make(cx + t * 0.72f - 5.0f, cy + t * 0.35f - 3.0f - (float)i * 0.3f, 5.0f, 5.0f), col);
    }
}

static void draw_icon_repeat(nv_canvas *c, float cx, float cy, float s, nv_color col) {
    float w = s * 0.7f;
    float h = s * 0.45f;
    nv_canvas_draw_line(c, cx - w * 0.5f, cy + h * 0.3f, cx + w * 0.35f, cy + h * 0.3f, 2.0f, col);
    nv_canvas_draw_line(c, cx - w * 0.5f, cy - h * 0.3f, cx + w * 0.35f, cy - h * 0.3f, 2.0f, col);
    nv_canvas_draw_line(c, cx + w * 0.35f, cy + h * 0.3f, cx + w * 0.5f, cy - h * 0.05f, 2.0f, col);
    nv_canvas_draw_line(c, cx + w * 0.5f, cy - h * 0.05f, cx + w * 0.35f, cy - h * 0.3f, 2.0f, col);
    nv_canvas_fill_rect(c, nv_rect_make(cx - w * 0.5f - 3.0f, cy + h * 0.3f - 3.0f, 5.0f, 5.0f), col);
}

static void draw_icon_search(nv_canvas *c, float cx, float cy, float s, nv_color col) {
    float r = s * 0.32f;
    nv_canvas_stroke_circle(c, cx - s * 0.08f, cy - s * 0.08f, r, 2.0f, col);
    nv_canvas_draw_line(c, cx - s * 0.08f + r * 0.7f, cy - s * 0.08f + r * 0.7f,
                        cx + s * 0.32f, cy + s * 0.32f, 2.5f, col);
}

static void draw_icon_note(nv_canvas *c, float cx, float cy, float s, nv_color col) {
    float r = s * 0.16f;
    nv_canvas_fill_circle(c, cx - s * 0.12f, cy + s * 0.28f, r, col);
    nv_canvas_fill_circle(c, cx + s * 0.22f, cy + s * 0.18f, r, col);
    nv_canvas_fill_rect(c, nv_rect_make(cx - s * 0.12f + r - 1.5f, cy - s * 0.28f, 2.5f, s * 0.56f), col);
    nv_canvas_fill_rect(c, nv_rect_make(cx + s * 0.22f + r - 1.5f, cy - s * 0.38f, 2.5f, s * 0.56f), col);
    nv_canvas_fill_rect(c, nv_rect_make(cx - s * 0.12f + r - 1.5f, cy - s * 0.38f, s * 0.34f + 3.0f, 2.5f), col);
}

static void draw_icon_home(nv_canvas *c, float cx, float cy, float s, nv_color col) {
    float w = s * 0.8f;
    int i;
    for (i = 0; i < (int)(w * 0.5f); i++) {
        float t = (float)i / (w * 0.5f);
        float half = (w * 0.5f) * (1.0f - t);
        nv_canvas_fill_rect(c, nv_rect_make(cx - half, cy - w * 0.45f + (float)i, half * 2.0f, 1.3f), col);
    }
    nv_canvas_fill_round_rect(c, nv_rect_make(cx - w * 0.32f, cy - w * 0.02f, w * 0.64f, w * 0.48f), 2.0f, col);
}

static void draw_icon_library(nv_canvas *c, float cx, float cy, float s, nv_color col) {
    int i;
    for (i = 0; i < 3; i++) {
        float x = cx - s * 0.35f + (float)i * s * 0.3f;
        float h = s * (i == 1 ? 0.7f : 0.55f);
        nv_canvas_fill_round_rect(c, nv_rect_make(x, cy - h * 0.5f, s * 0.16f, h), 2.0f, col);
    }
}

static void draw_icon_radio(nv_canvas *c, float cx, float cy, float s, nv_color col) {
    nv_canvas_fill_round_rect(c, nv_rect_make(cx - s * 0.45f, cy - s * 0.1f, s * 0.9f, s * 0.5f), 4.0f, col);
    nv_canvas_fill_circle(c, cx - s * 0.18f, cy + s * 0.15f, s * 0.14f, BG_TOP);
    nv_canvas_fill_circle(c, cx + s * 0.2f, cy + s * 0.15f, s * 0.14f, BG_TOP);
    nv_canvas_draw_line(c, cx + s * 0.15f, cy - s * 0.1f, cx + s * 0.4f, cy - s * 0.45f, 2.0f, col);
}

static void draw_icon_plus(nv_canvas *c, float cx, float cy, float s, nv_color col) {
    nv_canvas_fill_round_rect(c, nv_rect_make(cx - s * 0.4f, cy - s * 0.07f, s * 0.8f, s * 0.14f), 2.0f, col);
    nv_canvas_fill_round_rect(c, nv_rect_make(cx - s * 0.07f, cy - s * 0.4f, s * 0.14f, s * 0.8f), 2.0f, col);
}

typedef struct card_rect {
    float x, y, w, h;
} card_rect;

static void draw_card(nv_canvas *c, card_rect r, float radius, bool hover, float hover_t) {
    (void)hover;
    nv_rect rect = nv_rect_make(r.x, r.y, r.w, r.h);
    nv_color bg = lerp_color(CARD, CARD_HOVER, hover_t);
    nv_canvas_draw_shadow(c, rect, radius, 14.0f, NV_RGBA(0, 0, 0, 200), 0.45f + hover_t * 0.2f);
    nv_canvas_fill_round_rect(c, rect, radius, bg);
    nv_color border = lerp_color(CARD_BORDER, lerp_color(CARD_BORDER, ACCENT, 0.45f), hover_t);
    nv_canvas_stroke_round_rect(c, rect, radius, 1.0f, border);
    nv_canvas_fill_round_rect(c, nv_rect_make(r.x + 1, r.y + 1, r.w - 2, r.h * 0.45f), radius, NV_RGBA(255, 255, 255, 10));
}

static bool point_in(float px, float py, float x, float y, float w, float h) {
    return px >= x && py >= y && px < x + w && py < y + h;
}

static void draw_sidebar(nv_app *app, nv_canvas *c, float w, float h) {
    nv_canvas_fill_round_rect(c, nv_rect_make(0, 0, w, h), 0.0f, NV_RGB(12, 11, 20));
    nv_canvas_draw_line(c, w - 1.0f, 0, w - 1.0f, h, 1.0f, NV_RGB(32, 30, 48));

    float cx = w * 0.5f;
    nv_canvas_fill_round_rect(c, nv_rect_make(cx - 22, 28, 44, 44), 14.0f, ACCENT);
    nv_canvas_fill_round_rect(c, nv_rect_make(cx - 14, 36, 28, 28), 9.0f, NV_RGB(20, 16, 44));
    draw_icon_note(c, cx, 50, 22, ACCENT2);

    nv_canvas_draw_text(c, nv_app_font(app), cx - nv_text_width(nv_app_font(app), "NEUTRINO") * 0.5f,
                        86, "NEUTRINO", TEXT);
    nv_canvas_draw_text(c, nv_app_font(app), cx - nv_text_width(nv_app_font(app), "music") * 0.5f,
                        106, "music", TEXT_FAINT);

    const char *icons[3] = {"", "", ""};
    (void)icons;
    float iy = 160.0f;
    int i;
    for (i = 0; i < 3; i++) {
        float y = iy + (float)i * 58.0f;
        bool active = g.tab == i;
        bool hover = point_in((float)nv_app_input(app)->mouse_x, (float)nv_app_input(app)->mouse_y,
                              12, y - 4, w - 24, 48);
        if (active) {
            nv_canvas_fill_round_rect(c, nv_rect_make(12, y - 4, w - 24, 48), 12.0f, NV_RGBA(124, 92, 255, 40));
            nv_canvas_fill_round_rect(c, nv_rect_make(12, y + 8, 3.5f, 24), 2.0f, ACCENT);
        } else if (hover) {
            nv_canvas_fill_round_rect(c, nv_rect_make(12, y - 4, w - 24, 48), 12.0f, NV_RGBA(255, 255, 255, 8));
        }
        nv_color ic = active ? ACCENT : TEXT_DIM;
        float ix = 30.0f;
        if (i == 0) draw_icon_home(c, ix, y + 20, 20, ic);
        if (i == 1) draw_icon_library(c, ix, y + 20, 20, ic);
        if (i == 2) draw_icon_radio(c, ix, y + 20, 20, ic);
        nv_canvas_draw_text(c, nv_app_font(app), ix + 20, y + 12, tab_names[i],
                            active ? TEXT : TEXT_DIM);
    }

    nv_canvas_draw_text(c, nv_app_font(app), 20, h - 96, "LIBRARY", TEXT_FAINT);
    const char *quick[] = {"Liked", "Recent", "Downloads"};
    for (i = 0; i < 3; i++) {
        float y = h - 72 + (float)i * 24.0f;
        nv_canvas_fill_circle(c, 28, y + 8, 4.0f, i == 0 ? PINK : i == 1 ? ACCENT2 : GREEN);
        nv_canvas_draw_text(c, nv_app_font(app), 40, y, quick[i], TEXT_DIM);
    }
}

static void draw_header(nv_app *app, nv_canvas *c, float x, float w) {
    nv_font *font = nv_app_font(app);
    nv_canvas_draw_text(c, font, x, 36, "Good evening", TEXT_FAINT);

    char title[64];
    if (g.tab == 0) snprintf(title, sizeof(title), "Your Sound, Elevated");
    else if (g.tab == 1) snprintf(title, sizeof(title), "Library");
    else snprintf(title, sizeof(title), "Radio");
    nv_canvas_draw_text(c, font, x, 58, title, TEXT);

    float search_w = 260.0f;
    float search_x = x + w - search_w - 8.0f;
    nv_rect search = nv_rect_make(search_x, 44, search_w, 40);
    nv_canvas_fill_round_rect(c, search, 12.0f, NV_RGB(20, 19, 32));
    nv_canvas_stroke_round_rect(c, search, 12.0f, 1.0f, NV_RGB(42, 40, 64));
    draw_icon_search(c, search_x + 22, 64, 18, TEXT_FAINT);
    if (g.search[0]) {
        nv_canvas_draw_text(c, font, search_x + 40, 56, g.search, TEXT);
    } else {
        nv_canvas_draw_text(c, font, search_x + 40, 56, "Search…", TEXT_FAINT);
    }
}

static void draw_stat_card(nv_app *app, nv_canvas *c, card_rect r, const char *label,
                           const char *value, const char *delta, nv_color accent, float t) {
    draw_card(c, r, 16.0f, false, t);
    nv_font *font = nv_app_font(app);
    nv_canvas_fill_round_rect(c, nv_rect_make(r.x + 18, r.y + 16, 34, 34), 10.0f,
                              NV_RGBA((accent >> 16) & 0xFF, (accent >> 8) & 0xFF, accent & 0xFF, 45));
    nv_canvas_fill_circle(c, r.x + 35, r.y + 33, 5.5f, accent);
    nv_canvas_draw_text(c, font, r.x + 62, r.y + 24, label, TEXT_DIM);
    nv_canvas_draw_text(c, font, r.x + 18, r.y + 58, value, TEXT);
    if (delta) {
        nv_canvas_draw_text(c, font, r.x + 18, r.y + 80, delta, GREEN);
    }
}

static void draw_waveform_card(nv_app *app, nv_canvas *c, card_rect r, float pulse) {
    draw_card(c, r, 18.0f, false, 0.0f);
    nv_font *font = nv_app_font(app);
    nv_canvas_draw_text(c, font, r.x + 22, r.y + 18, "Live waveform", TEXT_DIM);
    nv_canvas_draw_text(c, font, r.x + r.w - 22 - nv_text_width(font, "120 BPM"),
                        r.y + 18, "120 BPM", ACCENT2);

    float gx = r.x + 22;
    float gy = r.y + 56;
    float gw = r.w - 44;
    float gh = r.h - 90;

    int grid;
    for (grid = 1; grid < 4; grid++) {
        float yy = gy + gh * ((float)grid / 4.0f);
        nv_canvas_draw_dashed_line(c, gx, yy, gx + gw, yy, 1.0f, 4.0f, 6.0f, NV_RGB(40, 38, 60));
    }

    float mid = gy + gh * 0.5f;
    int i;
    int bars = 56;
    float bw = gw / (float)bars;
    for (i = 0; i < bars; i++) {
        int idx = (i * HISTORY) / bars;
        float v = g.waveform[idx];
        float boost = 0.7f + 0.3f * pulse * (0.5f + 0.5f * sinf((float)i * 0.4f + pulse * 3.0f));
        float bh = v * gh * 0.46f * boost;
        float t = (float)i / (float)bars;
        nv_color col = lerp_color(ACCENT, ACCENT2, t);
        col = lerp_color(col, PINK, t * t * 0.5f);
        nv_canvas_fill_round_rect(c, nv_rect_make(gx + (float)i * bw + 1.0f, mid - bh, bw - 2.0f, bh * 2.0f),
                                  bw * 0.4f, col);
    }

    nv_canvas_draw_text(c, font, gx, r.y + r.h - 40, "Section A · 0:42", TEXT_FAINT);
    nv_canvas_draw_text(c, font, gx + gw - nv_text_width(font, "peak -3.2 dB"), r.y + r.h - 40,
                        "peak -3.2 dB", TEXT_FAINT);
}

static void draw_eq_card(nv_app *app, nv_canvas *c, card_rect r, float t) {
    draw_card(c, r, 18.0f, false, 0.0f);
    nv_font *font = nv_app_font(app);
    nv_canvas_draw_text(c, font, r.x + 22, r.y + 18, "Equalizer", TEXT_DIM);
    nv_canvas_draw_text(c, font, r.x + r.w - 22 - nv_text_width(font, "Studio"),
                        r.y + 18, "Studio", GREEN);

    float gx = r.x + 22;
    float gy = r.y + 52;
    float gw = r.w - 44;
    float gh = r.h - 80;
    float bw = gw / (float)EQ_BANDS;
    int i;
    for (i = 0; i < EQ_BANDS; i++) {
        float target = g.eq_target[i];
        g.eq[i] = lerpf(g.eq[i], target, 0.12f);
        float bh = g.eq[i] * gh;
        float x = gx + (float)i * bw + 4.0f;
        float w = bw - 8.0f;
        nv_color track = NV_RGB(32, 30, 48);
        nv_color col = lerp_color(ACCENT, ACCENT2, (float)i / (float)EQ_BANDS);
        col = lerp_color(col, GREEN, g.eq[i] * 0.35f);
        nv_canvas_fill_round_rect(c, nv_rect_make(x, gy, w, gh), w * 0.5f, track);
        nv_canvas_fill_round_rect(c, nv_rect_make(x, gy + gh - bh, w, bh), w * 0.5f, col);
        nv_canvas_fill_circle(c, x + w * 0.5f, gy + gh - bh, w * 0.35f, NV_RGB(255, 255, 255));
    }
    const char *bands[] = {"60", "", "250", "", "1k", "", "4k", ""};
    for (i = 0; i < 8; i++) {
        if (!bands[i][0]) continue;
        float x = gx + (float)i * (gw / 8.0f) + 2.0f;
        nv_canvas_draw_text(c, font, x, gy + gh + 10, bands[i], TEXT_FAINT);
    }
    (void)t;
}

static void draw_library_panel(nv_app *app, nv_canvas *c, card_rect r, float mx, float my) {
    draw_card(c, r, 18.0f, false, 0.0f);
    nv_font *font = nv_app_font(app);
    nv_canvas_draw_text(c, font, r.x + 22, r.y + 18, "Made for you", TEXT_DIM);
    nv_canvas_draw_text(c, font, r.x + r.w - 22 - nv_text_width(font, "See all"),
                        r.y + 18, "See all", ACCENT2);

    int i;
    float row_y = r.y + 48;
    float row_h = 52.0f;
    for (i = 0; i < SONG_COUNT; i++) {
        float y = row_y + (float)i * row_h;
        if (y + row_h > r.y + r.h) break;
        bool hover = point_in(mx, my, r.x + 12, y, r.w - 24, row_h - 4);
        bool is_current = i == g.current;
        if (hover || is_current) {
            nv_color bg = is_current ? NV_RGBA(124, 92, 255, 28) : NV_RGBA(255, 255, 255, 8);
            nv_canvas_fill_round_rect(c, nv_rect_make(r.x + 12, y, r.w - 24, row_h - 4), 12.0f, bg);
        }

        float art = y + 5.0f;
        float art_s = row_h - 14.0f;
        nv_color art_c1 = lerp_color(ACCENT, PINK, (float)i / (float)SONG_COUNT);
        nv_color art_c2 = lerp_color(ACCENT2, GREEN, (float)i / (float)SONG_COUNT);
        nv_canvas_fill_vertical_gradient(c, nv_rect_make(r.x + 22, art, art_s, art_s), art_c1, art_c2);
        nv_canvas_fill_round_rect(c, nv_rect_make(r.x + 22 + art_s * 0.25f, art + art_s * 0.25f,
                                                  art_s * 0.5f, art_s * 0.5f), art_s * 0.25f,
                                  NV_RGBA(255, 255, 255, 40));
        if (is_current && g.playing) {
            draw_icon_pause(c, r.x + 22 + art_s * 0.5f, art + art_s * 0.5f, art_s * 0.4f, NV_RGB(255, 255, 255));
        } else if (is_current) {
            draw_icon_play(c, r.x + 22 + art_s * 0.5f, art + art_s * 0.5f, art_s * 0.45f, NV_RGB(255, 255, 255));
        }

        float tx = r.x + 22 + art_s + 16.0f;
        nv_canvas_draw_text(c, font, tx, y + 6, g.songs[i].title, is_current ? ACCENT2 : TEXT);
        nv_canvas_draw_text(c, font, tx, y + 25, g.songs[i].artist, TEXT_DIM);

        char dur[16];
        fmt_time(g.songs[i].duration, dur, sizeof(dur));
        nv_canvas_draw_text(c, font, r.x + r.w - 22 - nv_text_width(font, dur), y + 14, dur, TEXT_FAINT);

        if (hover) {
            draw_icon_play(c, r.x + r.w - 70, y + row_h * 0.5f - 2.0f, 16, TEXT);
        }
    }
}

static void draw_now_playing(nv_app *app, nv_canvas *c, float x, float y, float w, float h,
                             float mx, float my, float pulse) {
    card_rect r = {x, y, w, h};
    draw_card(c, r, 20.0f, false, 0.0f);
    nv_font *font = nv_app_font(app);
    song *s = &g.songs[g.current];

    nv_canvas_draw_text(c, font, x + 24, y + 20, "NOW PLAYING", TEXT_FAINT);

    float art_s = w - 48.0f;
    float max_art = h - 260.0f;
    if (max_art < 80.0f) max_art = 80.0f;
    if (art_s > max_art) art_s = max_art;
    if (art_s > w - 48.0f) art_s = w - 48.0f;
    float art_x = x + (w - art_s) * 0.5f;
    float art_y = y + 48.0f;
    float t = g.elapsed * 0.4f;
    nv_color c1 = lerp_color(ACCENT, PINK, 0.5f + 0.5f * sinf(t));
    nv_color c2 = lerp_color(ACCENT2, GREEN, 0.5f + 0.5f * cosf(t * 0.7f));
    nv_canvas_draw_shadow(c, nv_rect_make(art_x, art_y, art_s, art_s), 18.0f, 20.0f, NV_RGBA(0, 0, 0, 180), 0.5f);
    nv_canvas_fill_vertical_gradient(c, nv_rect_make(art_x, art_y, art_s, art_s), c1, c2);

    float gx = art_x + art_s * 0.5f;
    float gy = art_y + art_s * 0.5f;
    int ring;
    for (ring = 0; ring < 3; ring++) {
        float rr = art_s * (0.18f + (float)ring * 0.12f) + pulse * 6.0f * (float)(3 - ring) * 0.33f;
        nv_canvas_stroke_circle(c, gx, gy, rr, 2.0f, NV_RGBA(255, 255, 255, (uint32_t)(50 - ring * 12)));
    }
    nv_canvas_fill_circle(c, gx, gy, art_s * 0.10f, NV_RGB(255, 255, 255));
    draw_icon_note(c, gx, gy, art_s * 0.22f, NV_RGBA(20, 16, 44, 220));

    float info_y = art_y + art_s + 20.0f;
    float title_w = nv_text_width(font, s->title);
    nv_canvas_draw_text(c, font, x + 24 + (w - 48 - title_w) * 0.5f, info_y, s->title, TEXT);
    float artist_w = nv_text_width(font, s->artist);
    nv_canvas_draw_text(c, font, x + 24 + (w - 48 - artist_w) * 0.5f, info_y + 24, s->artist, TEXT_DIM);

    bool heart_hover = point_in(mx, my, x + w - 56, info_y - 4, 40, 40);
    if (heart_hover) g.heart_hover = lerpf(g.heart_hover, 1.0f, 0.15f);
    else g.heart_hover = lerpf(g.heart_hover, 0.0f, 0.15f);
    nv_color heart_c = g.liked ? PINK : (g.heart_hover > 0.3f ? TEXT : TEXT_FAINT);
    draw_icon_heart(c, x + w - 40, info_y + 12, 22 + g.heart_hover * 3.0f, g.liked, heart_c);

    float bar_y = info_y + 56.0f;
    float bar_w = w - 48.0f;
    char t1[16], t2[16];
    fmt_time(g.position, t1, sizeof(t1));
    fmt_time(s->duration, t2, sizeof(t2));
    float frac = clampf(g.position / s->duration, 0.0f, 1.0f);

    nv_rect track = nv_rect_make(x + 24, bar_y, bar_w, 6.0f);
    nv_canvas_fill_round_rect(c, track, 3.0f, NV_RGB(36, 34, 54));
    nv_color fill_c = lerp_color(ACCENT, ACCENT2, frac);
    if (frac > 0.01f) {
        nv_canvas_fill_round_rect(c, nv_rect_make(track.x, track.y, track.w * frac, track.h), 3.0f, fill_c);
    }
    nv_canvas_fill_circle(c, track.x + track.w * frac, track.y + 3.0f, 6.0f + pulse * 1.5f, NV_RGB(255, 255, 255));
    nv_canvas_fill_circle(c, track.x + track.w * frac, track.y + 3.0f, 3.5f, fill_c);

    nv_canvas_draw_text(c, font, x + 24, bar_y + 14, t1, TEXT_FAINT);
    nv_canvas_draw_text(c, font, x + 24 + bar_w - nv_text_width(font, t2), bar_y + 14, t2, TEXT_FAINT);

    float ctrl_y = bar_y + 52.0f;
    float ccx = x + w * 0.5f;

    bool sh_hover = point_in(mx, my, ccx - 110, ctrl_y - 16, 40, 40);
    draw_icon_shuffle(c, ccx - 90, ctrl_y, 20, g.shuffle ? ACCENT : (sh_hover ? TEXT : TEXT_FAINT));

    bool prev_hover = point_in(mx, my, ccx - 56, ctrl_y - 18, 44, 44);
    draw_icon_prev(c, ccx - 36, ctrl_y, 24, prev_hover ? TEXT : TEXT_DIM);

    bool ph = point_in(mx, my, ccx - 26, ctrl_y - 26, 52, 52);
    if (ph) g.play_hover = lerpf(g.play_hover, 1.0f, 0.2f);
    else g.play_hover = lerpf(g.play_hover, 0.0f, 0.2f);
    float pr = 24.0f + g.play_hover * 2.0f;
    nv_canvas_draw_shadow(c, nv_rect_make(ccx - pr, ctrl_y - pr, pr * 2, pr * 2), pr, 10.0f,
                          NV_RGBA(124, 92, 255, 160), 0.5f + g.play_hover * 0.3f);
    nv_canvas_fill_circle(c, ccx, ctrl_y, pr, lerp_color(ACCENT, ACCENT2, g.play_hover));
    if (g.playing) draw_icon_pause(c, ccx, ctrl_y, 22, NV_RGB(255, 255, 255));
    else draw_icon_play(c, ccx, ctrl_y, 24, NV_RGB(255, 255, 255));

    bool next_hover = point_in(mx, my, ccx + 12, ctrl_y - 18, 44, 44);
    draw_icon_next(c, ccx + 36, ctrl_y, 24, next_hover ? TEXT : TEXT_DIM);

    bool rp_hover = point_in(mx, my, ccx + 70, ctrl_y - 16, 40, 40);
    draw_icon_repeat(c, ccx + 90, ctrl_y, 20, g.repeat ? ACCENT : (rp_hover ? TEXT : TEXT_FAINT));

    float vol_y = ctrl_y + 44.0f;
    nv_canvas_draw_text(c, font, x + 24, vol_y - 6, "VOL", TEXT_FAINT);
    float vx = x + 56.0f;
    float vw = w - 80.0f;
    nv_rect vtrack = nv_rect_make(vx, vol_y, vw, 5.0f);
    nv_canvas_fill_round_rect(c, vtrack, 2.5f, NV_RGB(36, 34, 54));
    nv_canvas_fill_round_rect(c, nv_rect_make(vtrack.x, vtrack.y, vtrack.w * g.volume, vtrack.h), 2.5f, ACCENT2);
    nv_canvas_fill_circle(c, vtrack.x + vtrack.w * g.volume, vol_y + 2.5f, 6.0f, NV_RGB(255, 255, 255));

    bool vol_hit = point_in(mx, my, vx - 8, vol_y - 10, vw + 16, 25);
    if (vol_hit && nv_app_input(app)->mouse_down[NV_MOUSE_LEFT]) {
        g.volume = clampf((mx - vx) / vw, 0.0f, 1.0f);
    }
    bool track_hit = point_in(mx, my, track.x, track.y - 8, track.w, 22);
    if (track_hit && nv_app_input(app)->mouse_down[NV_MOUSE_LEFT]) {
        g.position = clampf((mx - track.x) / track.w, 0.0f, 1.0f) * s->duration;
    }
}

static void draw_mood_cards(nv_app *app, nv_canvas *c, float x, float y, float w, float h, float mx, float my) {
    const char *titles[] = {"Deep Focus", "Night Drive", "Fresh Finds"};
    const char *subs[] = {"Ambient", "Synthwave", "Weekly mix"};
    nv_color cols[3];
    cols[0] = ACCENT;
    cols[1] = PINK;
    cols[2] = GREEN;
    nv_font *font = nv_app_font(app);
    float gap = 12.0f;
    float cw = (w - gap * 2.0f) / 3.0f;
    float ch = h < 120.0f ? h : 120.0f;
    int i;
    for (i = 0; i < 3; i++) {
        float cx = x + (float)i * (cw + gap);
        bool hover = point_in(mx, my, cx, y, cw, ch);
        card_rect r = {cx, y, cw, ch};
        draw_card(c, r, 14.0f, hover, hover ? 1.0f : 0.0f);
        nv_color accent = cols[i];
        nv_canvas_fill_round_rect(c, nv_rect_make(cx + 12, y + 12, 30, 30), 9.0f,
                                  NV_RGBA((accent >> 16) & 0xFF, (accent >> 8) & 0xFF, accent & 0xFF, 55));
        draw_icon_note(c, cx + 27, y + 27, 16, accent);
        nv_canvas_draw_text(c, font, cx + 12, y + 52, titles[i], TEXT);
        nv_canvas_draw_text(c, font, cx + 12, y + 74, subs[i], TEXT_FAINT);
        if (hover) {
            draw_icon_plus(c, cx + cw - 24, y + 27, 14, accent);
        }
    }
}

static void on_frame(nv_app *app, void *ud) {
    (void)ud;
    nv_canvas *c = nv_app_canvas(app);
    nv_font *font = nv_app_font(app);
    nv_input *in = nv_app_input(app);
    float mx = (float)in->mouse_x;
    float my = (float)in->mouse_y;
    float w = (float)c->width;
    float h = (float)c->height;

    g.elapsed += (float)nv_app_delta_time(app);
    if (g.playing) {
        g.position += (float)nv_app_delta_time(app);
        if (g.position >= g.songs[g.current].duration) {
            g.position = 0;
            g.current = (g.current + 1) % SONG_COUNT;
        }
    }
    g.pulse = 0.5f + 0.5f * sinf(g.elapsed * 4.5f);
    if (g.playing) {
        int i;
        for (i = 0; i < EQ_BANDS; i++) {
            g.eq_target[i] = 0.15f + 0.75f * fabsf(
                sinf(g.elapsed * (2.0f + (float)i * 0.35f) + (float)i) *
                cosf(g.elapsed * 1.3f + (float)i * 0.5f));
        }
    }

    nv_canvas_fill_vertical_gradient(c, nv_rect_make(0, 0, w, h), BG_TOP, BG_BOT);

    nv_canvas_fill_circle(c, w * 0.75f, -80.0f, 260.0f, NV_RGBA(124, 92, 255, 28));
    nv_canvas_fill_circle(c, w * 0.15f, h + 60.0f, 220.0f, NV_RGBA(64, 194, 255, 18));

    float sb_w = 200.0f;
    draw_sidebar(app, c, sb_w, h);

    float margin = 28.0f;
    float content_x = sb_w + margin;
    float content_w = w - sb_w - margin * 2.0f;

    draw_header(app, c, content_x, content_w);

    if (g.tab == 1) {
        card_rect lib = {content_x, 110.0f, content_w, h - 140.0f};
        draw_library_panel(app, c, lib, mx, my);
    } else if (g.tab == 2) {
        card_rect rad = {content_x, 110.0f, content_w, h - 140.0f};
        draw_card(c, rad, 18.0f, false, 0.0f);
        nv_canvas_draw_text(c, font, rad.x + 22, rad.y + 18, "Station presets", TEXT_DIM);
        const char *stations[] = {"Lofi Beats 24/7", "Synthwave Radio", "Deep House Nights", "Classical Focus"};
        int i;
        for (i = 0; i < 4; i++) {
            float y = rad.y + 56.0f + (float)i * 72.0f;
            if (y + 60 > rad.y + rad.h) break;
            bool hover = point_in(mx, my, rad.x + 16, y, rad.w - 32, 60.0f);
            nv_color bg = hover ? CARD_HOVER : NV_RGB(20, 19, 34);
            nv_canvas_fill_round_rect(c, nv_rect_make(rad.x + 16, y, rad.w - 32, 60.0f), 14.0f, bg);
            nv_color art_c = lerp_color(ACCENT, (i & 1) ? PINK : GREEN, (float)i / 4.0f);
            nv_canvas_fill_round_rect(c, nv_rect_make(rad.x + 26, y + 10, 40, 40), 10.0f, art_c);
            draw_icon_radio(c, rad.x + 46, y + 30, 20, NV_RGB(255, 255, 255));
            nv_canvas_draw_text(c, font, rad.x + 80, y + 12, stations[i], TEXT);
            nv_canvas_draw_text(c, font, rad.x + 80, y + 34, "Live · listening now", TEXT_FAINT);
            if (hover) {
                draw_icon_play(c, rad.x + rad.w - 44, y + 30, 18, TEXT);
            }
        }
    } else {
        float stat_h = 112.0f;
        float stat_y = 106.0f;
        float gap = 16.0f;
        float stat_w = (content_w - gap * 2.0f) / 3.0f;
        draw_stat_card(app, c, (card_rect){content_x, stat_y, stat_w, stat_h},
                       "Weekly listeners", "24,891", "+12.4% this week", ACCENT, 0);
        draw_stat_card(app, c, (card_rect){content_x + stat_w + gap, stat_y, stat_w, stat_h},
                       "Streams today", "8,402", "+3.1% vs yesterday", GREEN, 0);
        draw_stat_card(app, c, (card_rect){content_x + (stat_w + gap) * 2.0f, stat_y, stat_w, stat_h},
                       "Playlist saves", "1,276", "+8.7% this week", PINK, 0);

        float mood_y = stat_y + stat_h + 16.0f;
        float mood_h = 118.0f;
        draw_mood_cards(app, c, content_x, mood_y, content_w, mood_h, mx, my);

        float mid_y = mood_y + mood_h + 16.0f;
        float mid_h = 218.0f;
        float wave_w = content_w * 0.60f;
        draw_waveform_card(app, c, (card_rect){content_x, mid_y, wave_w, mid_h}, g.pulse);
        draw_eq_card(app, c, (card_rect){content_x + wave_w + 16.0f, mid_y, content_w - wave_w - 16.0f, mid_h}, g.elapsed);

        float bot_y = mid_y + mid_h + 16.0f;
        float bot_h = h - bot_y - 28.0f;
        if (bot_h > 300.0f) {
            float lib_w = content_w * 0.54f;
            float right_w = content_w - lib_w - 16.0f;
            float right_x = content_x + lib_w + 16.0f;
            draw_library_panel(app, c, (card_rect){content_x, bot_y, lib_w, bot_h}, mx, my);
            draw_now_playing(app, c, right_x, bot_y, right_w, bot_h, mx, my, g.pulse);
        } else if (bot_h > 160.0f) {
            float lib_w = content_w * 0.54f;
            draw_library_panel(app, c, (card_rect){content_x, bot_y, lib_w, bot_h}, mx, my);
            draw_mood_cards(app, c, content_x + lib_w + 16.0f, bot_y,
                            content_w - lib_w - 16.0f, bot_h, mx, my);
        }
    }

    if (in->mouse_pressed[NV_MOUSE_LEFT]) {
        int i;
        for (i = 0; i < 3; i++) {
            float y = 160.0f + (float)i * 58.0f;
            if (point_in(mx, my, 12, y - 4, sb_w - 24, 48)) {
                g.tab = i;
            }
        }
        if (g.tab == 1) {
            float r_x = content_x, r_y = 110.0f;
            float row_y = r_y + 52.0f;
            float row_h = 56.0f;
            for (i = 0; i < SONG_COUNT; i++) {
                float y = row_y + (float)i * row_h;
                if (point_in(mx, my, r_x + 12, y, content_w - 24, row_h - 4)) {
                    if (g.current == i) g.playing = !g.playing;
                    else {
                        g.current = i;
                        g.position = 0;
                        g.playing = true;
                    }
                }
            }
        }
        float ccx = 0.0f;
        float w2 = 0.0f;
        (void)ccx;
        (void)w2;
        if (g.tab == 0) {
            float bot_y;
            float stat_h = 112.0f, stat_y = 106.0f, mood_h = 118.0f, mid_h = 218.0f;
            bot_y = stat_y + stat_h + 16.0f + mood_h + 16.0f + mid_h + 16.0f;
            float bot_h = h - bot_y - 28.0f;
            if (bot_h > 300.0f) {
                float gap = 16.0f;
                float lib_w = content_w * 0.54f;
                float right_w = content_w - lib_w - gap;
                float right_x = content_x + lib_w + gap;
                if (point_in(mx, my, right_x, bot_y, right_w, bot_h)) {
                    float art_y = bot_y + 48.0f;
                    float art_s = right_w - 48.0f;
                    float info_y = art_y + art_s + 20.0f;
                    float bar_y = info_y + 56.0f;
                    float ctrl_y = bar_y + 52.0f;
                    float pcx = right_x + right_w * 0.5f;
                    if (point_in(mx, my, pcx - 26, ctrl_y - 26, 52, 52)) {
                        g.playing = !g.playing;
                    } else if (point_in(mx, my, pcx + 12, ctrl_y - 18, 44, 44)) {
                        g.current = (g.current + 1) % SONG_COUNT;
                        g.position = 0;
                    } else if (point_in(mx, my, pcx - 56, ctrl_y - 18, 44, 44)) {
                        g.current = (g.current + SONG_COUNT - 1) % SONG_COUNT;
                        g.position = 0;
                    } else if (point_in(mx, my, right_x + right_w - 56, info_y - 4, 40, 40)) {
                        g.liked = !g.liked;
                    }
                }
            }
        }
    }
}

static void on_shutdown(nv_app *app, void *ud) {
    (void)app;
    (void)ud;
    nv_log_info("showcase clean exit");
}

int main(int argc, char **argv) {
    nv_app_desc desc = nv_app_desc_default();
    desc.title = "Neutrino Showcase";
    desc.width = 1360;
    desc.height = 940;
    desc.config.log_level = NV_LOG_INFO;

    int i;
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--tall")) {
            desc.height = 1420;
        }
    }

    nv_app *app = nv_app_create(&desc);
    if (!app) return 1;
    nv_app_set_init(app, on_init, NULL);
    nv_app_set_event(app, on_event, NULL);
    nv_app_set_frame(app, on_frame, NULL);
    nv_app_set_shutdown(app, on_shutdown, NULL);
    int rc = nv_app_run(app);
    nv_app_destroy(app);
    return rc;
}
