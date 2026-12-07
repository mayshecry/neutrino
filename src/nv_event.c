#include "neutrino/nv_event.h"

#include <string.h>

void nv_event_queue_init(nv_event_queue *queue) {
    queue->head = 0;
    queue->count = 0;
    queue->dropped = 0;
}

bool nv_event_queue_push(nv_event_queue *queue, const nv_event *event) {
    if (queue->count >= NV_EVENT_QUEUE_SIZE) {
        queue->dropped++;
        return false;
    }
    int tail = (queue->head + queue->count) % NV_EVENT_QUEUE_SIZE;
    queue->events[tail] = *event;
    queue->count++;
    return true;
}

bool nv_event_queue_pop(nv_event_queue *queue, nv_event *out) {
    if (queue->count == 0) {
        return false;
    }
    *out = queue->events[queue->head];
    queue->head = (queue->head + 1) % NV_EVENT_QUEUE_SIZE;
    queue->count--;
    return true;
}

void nv_event_queue_clear(nv_event_queue *queue) {
    queue->head = 0;
    queue->count = 0;
}

void nv_input_begin_frame(nv_input *input) {
    memset(input->mouse_pressed, 0, sizeof(input->mouse_pressed));
    memset(input->mouse_released, 0, sizeof(input->mouse_released));
    memset(input->key_pressed, 0, sizeof(input->key_pressed));
    memset(input->key_released, 0, sizeof(input->key_released));
    input->mouse_dx = 0;
    input->mouse_dy = 0;
    input->wheel_dx = 0.0f;
    input->wheel_dy = 0.0f;
    input->text_length = 0;
    input->text[0] = '\0';
}

void nv_input_end_frame(nv_input *input) {
    (void)input;
}

bool nv_input_key_down(const nv_input *input, nv_key key) {
    if (key < 0 || key >= NV_KEY_COUNT) return false;
    return input->key_down[key];
}

bool nv_input_key_pressed(const nv_input *input, nv_key key) {
    if (key < 0 || key >= NV_KEY_COUNT) return false;
    return input->key_pressed[key];
}

bool nv_input_mouse_down(const nv_input *input, nv_mouse_button button) {
    if (button < 0 || button >= NV_MOUSE_BUTTON_COUNT) return false;
    return input->mouse_down[button];
}

bool nv_input_mouse_pressed(const nv_input *input, nv_mouse_button button) {
    if (button < 0 || button >= NV_MOUSE_BUTTON_COUNT) return false;
    return input->mouse_pressed[button];
}

bool nv_input_mouse_released(const nv_input *input, nv_mouse_button button) {
    if (button < 0 || button >= NV_MOUSE_BUTTON_COUNT) return false;
    return input->mouse_released[button];
}
