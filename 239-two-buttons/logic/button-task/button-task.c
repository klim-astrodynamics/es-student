#include "button-task/button-task.h"

#include <stddef.h>

#include "systime/systime.h"

#define BUTTON_DEBOUNCE_US 20000

typedef enum {
    BUTTON_RELEASED,
    BUTTON_CONFIRM_PRESS,
    BUTTON_PRESSED,
    BUTTON_CONFIRM_RELEASE,
} button_state_t;

typedef struct {
    button_state_t state;
    uint64_t level_changed_us;
    uint32_t press_count;
    button_task_callback_t on_press;
} button_t;

static button_t buttons[PLATFORM_BUTTON_COUNT];

void button_task_init(platform_button_t button, button_task_callback_t on_press) {
    buttons[button] = (button_t){ .state = BUTTON_RELEASED, .on_press = on_press };
}

static void handle_button(platform_button_t id, uint64_t now_us) {
    button_t *button = &buttons[id];
    bool pressed = platform_button_read(id);

    switch (button->state) {
    case BUTTON_RELEASED:
        if (pressed) {
            button->level_changed_us = now_us;
            button->state = BUTTON_CONFIRM_PRESS;
        }
        break;
    case BUTTON_CONFIRM_PRESS:
        if (!pressed) {
            button->state = BUTTON_RELEASED;
        } else if (now_us - button->level_changed_us >= BUTTON_DEBOUNCE_US) {
            button->state = BUTTON_PRESSED;
            ++button->press_count;
            if (button->on_press != NULL) {
                button->on_press();
            }
        }
        break;
    case BUTTON_PRESSED:
        if (!pressed) {
            button->level_changed_us = now_us;
            button->state = BUTTON_CONFIRM_RELEASE;
        }
        break;
    case BUTTON_CONFIRM_RELEASE:
        if (pressed) {
            button->state = BUTTON_PRESSED;
        } else if (now_us - button->level_changed_us >= BUTTON_DEBOUNCE_US) {
            button->state = BUTTON_RELEASED;
        }
        break;
    }
}

void button_task_handle(void) {
    uint64_t now_us = systime_us();
    for (platform_button_t button = PLATFORM_BUTTON_1; button < PLATFORM_BUTTON_COUNT; ++button) {
        handle_button(button, now_us);
    }
}

bool button_task_is_pressed(platform_button_t button) {
    button_state_t state = buttons[button].state;
    return state == BUTTON_PRESSED || state == BUTTON_CONFIRM_RELEASE;
}

uint32_t button_task_get_press_count(platform_button_t button) {
    return buttons[button].press_count;
}
