#ifndef NV_EVENT_H
#define NV_EVENT_H

#include "nv_core.h"
#include "nv_config.h"

typedef enum nv_key {
    NV_KEY_UNKNOWN = 0,
    NV_KEY_A = 1,
    NV_KEY_B = 2,
    NV_KEY_C = 3,
    NV_KEY_D = 4,
    NV_KEY_E = 5,
    NV_KEY_F = 6,
    NV_KEY_G = 7,
    NV_KEY_H = 8,
    NV_KEY_I = 9,
    NV_KEY_J = 10,
    NV_KEY_K = 11,
    NV_KEY_L = 12,
    NV_KEY_M = 13,
    NV_KEY_N = 14,
    NV_KEY_O = 15,
    NV_KEY_P = 16,
    NV_KEY_Q = 17,
    NV_KEY_R = 18,
    NV_KEY_S = 19,
    NV_KEY_T = 20,
    NV_KEY_U = 21,
    NV_KEY_V = 22,
    NV_KEY_W = 23,
    NV_KEY_X = 24,
    NV_KEY_Y = 25,
    NV_KEY_Z = 26,
    NV_KEY_0 = 27,
    NV_KEY_1 = 28,
    NV_KEY_2 = 29,
    NV_KEY_3 = 30,
    NV_KEY_4 = 31,
    NV_KEY_5 = 32,
    NV_KEY_6 = 33,
    NV_KEY_7 = 34,
    NV_KEY_8 = 35,
    NV_KEY_9 = 36,
    NV_KEY_F1 = 37,
    NV_KEY_F2 = 38,
    NV_KEY_F3 = 39,
    NV_KEY_F4 = 40,
    NV_KEY_F5 = 41,
    NV_KEY_F6 = 42,
    NV_KEY_F7 = 43,
    NV_KEY_F8 = 44,
    NV_KEY_F9 = 45,
    NV_KEY_F10 = 46,
    NV_KEY_F11 = 47,
    NV_KEY_F12 = 48,
    NV_KEY_ESCAPE = 49,
    NV_KEY_ENTER = 50,
    NV_KEY_TAB = 51,
    NV_KEY_BACKSPACE = 52,
    NV_KEY_DELETE = 53,
    NV_KEY_LEFT = 54,
    NV_KEY_RIGHT = 55,
    NV_KEY_UP = 56,
    NV_KEY_DOWN = 57,
    NV_KEY_HOME = 58,
    NV_KEY_END = 59,
    NV_KEY_PAGE_UP = 60,
    NV_KEY_PAGE_DOWN = 61,
    NV_KEY_INSERT = 62,
    NV_KEY_SHIFT = 63,
    NV_KEY_CTRL = 64,
    NV_KEY_ALT = 65,
    NV_KEY_SUPER = 66,
    NV_KEY_SPACE = 67,
    NV_KEY_MINUS = 68,
    NV_KEY_EQUAL = 69,
    NV_KEY_LEFT_BRACKET = 70,
    NV_KEY_RIGHT_BRACKET = 71,
    NV_KEY_SEMICOLON = 72,
    NV_KEY_APOSTROPHE = 73,
    NV_KEY_COMMA = 74,
    NV_KEY_PERIOD = 75,
    NV_KEY_SLASH = 76,
    NV_KEY_BACKSLASH = 77,
    NV_KEY_GRAVE = 78,
    NV_KEY_COUNT = 79
} nv_key;

typedef enum nv_mouse_button {
    NV_MOUSE_LEFT = 0,
    NV_MOUSE_MIDDLE = 1,
    NV_MOUSE_RIGHT = 2,
    NV_MOUSE_BUTTON_COUNT = 3
} nv_mouse_button;

typedef enum nv_event_type {
    NV_EVENT_NONE = 0,
    NV_EVENT_QUIT,
    NV_EVENT_KEY_DOWN,
    NV_EVENT_KEY_UP,
    NV_EVENT_TEXT,
    NV_EVENT_MOUSE_DOWN,
    NV_EVENT_MOUSE_UP,
    NV_EVENT_MOUSE_MOVE,
    NV_EVENT_MOUSE_WHEEL,
    NV_EVENT_WINDOW_RESIZE,
    NV_EVENT_WINDOW_EXPOSE,
    NV_EVENT_WINDOW_FOCUS,
    NV_EVENT_WINDOW_BLUR,
    NV_EVENT_WINDOW_CLOSE
} nv_event_type;

typedef struct nv_event {
    nv_event_type type;
    int window;
    union {
        struct {
            int key;
            bool repeat;
        } key;
        struct {
            char text[32];
            int length;
        } text;
        struct {
            int button;
            int x;
            int y;
        } mouse;
        struct {
            int x;
            int y;
            int dx;
            int dy;
        } motion;
        struct {
            float dx;
            float dy;
        } wheel;
        struct {
            int width;
            int height;
        } resize;
    } data;
} nv_event;

typedef struct nv_input {
    int mouse_x;
    int mouse_y;
    int mouse_dx;
    int mouse_dy;
    bool mouse_down[NV_MOUSE_BUTTON_COUNT];
    bool mouse_pressed[NV_MOUSE_BUTTON_COUNT];
    bool mouse_released[NV_MOUSE_BUTTON_COUNT];
    float wheel_dx;
    float wheel_dy;
    bool key_down[NV_KEY_COUNT];
    bool key_pressed[NV_KEY_COUNT];
    bool key_released[NV_KEY_COUNT];
    char text[32];
    int text_length;
    bool focused;
} nv_input;

typedef struct nv_event_queue {
    nv_event events[NV_EVENT_QUEUE_SIZE];
    int head;
    int count;
    uint64_t dropped;
} nv_event_queue;

void nv_event_queue_init(nv_event_queue *queue);
bool nv_event_queue_push(nv_event_queue *queue, const nv_event *event);
bool nv_event_queue_pop(nv_event_queue *queue, nv_event *out);
void nv_event_queue_clear(nv_event_queue *queue);

void nv_input_begin_frame(nv_input *input);
void nv_input_end_frame(nv_input *input);
bool nv_input_key_down(const nv_input *input, nv_key key);
bool nv_input_key_pressed(const nv_input *input, nv_key key);
bool nv_input_mouse_down(const nv_input *input, nv_mouse_button button);
bool nv_input_mouse_pressed(const nv_input *input, nv_mouse_button button);
bool nv_input_mouse_released(const nv_input *input, nv_mouse_button button);

#endif
