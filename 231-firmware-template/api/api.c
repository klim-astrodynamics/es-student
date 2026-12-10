#include "api.h"

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <errno.h>

#include "pico/stdlib.h"
#include "led-task.h"
#include "button-task.h"
#include "log.h"
#include "device.h"
#include "profiling.h"

typedef void (*api_callback_t)(const command_t *command);

typedef struct {
    const char *name;
    const char *help;
    api_callback_t callback;
} api_command_t;

// прикидка: за член ряда 4 операции с double, 175 + 110 + 190 + 110 = 585 тактов;
// 1 000 000 членов по 585 тактов при 125 МГц — около 4,7 с
const uint32_t CALC_PI_TERMS = 1000000;
volatile double pi_result;

double calc_pi(uint32_t n) {
    double sum = 0.0;
    double sign = 1.0;

    for (uint32_t k = 0; k < n; k++) {
        // Прибавить очередной член ряда: ±1 / (2k + 1)
        sum += sign / (2.0 * k + 1.0);
        sign = -sign;
    }

    // Сумма ряда равна π/4
    return 4.0 * sum;
}

// Число без знака из десятичной записи. false — в записи не только цифры
// или число не помещается в uint32_t.
static bool parse_u32(const char *text, uint32_t *value) {
    // strtoul приняла бы и знак: из "-1" получилось бы 4294967295
    if (!isdigit((unsigned char)text[0])) {
        return false;
    }

    char *end;
    errno = 0;
    unsigned long number = strtoul(text, &end, 10);

    // после числа остались символы или число не поместилось
    if (*end != '\0' || errno == ERANGE || number > UINT32_MAX) {
        return false;
    }

    *value = (uint32_t)number;
    return true;
}

void cmd_uptime(const command_t *command) {
    printf("uptime: %llu ms\n", (unsigned long long)(time_us_64() / 1000));
}

void cmd_info(const command_t *command) {
    device_info();
}

static void print_led_state(void) {
    static const char *const state_names[] = {
        [LED_STATE_OFF] = "off",
        [LED_STATE_ON] = "on",
        [LED_STATE_BLINK] = "blink",
    };

    printf("led: %s, period %u ms\n", state_names[led_task_get_state()],
           (unsigned)led_task_get_period_ms());
}

static void cmd_led_enable(const command_t *command) {
    led_task_set_state(LED_STATE_ON);
    print_led_state();
}

static void cmd_led_disable(const command_t *command) {
    led_task_set_state(LED_STATE_OFF);
    print_led_state();
}

static void cmd_led_blink(const command_t *command) {
    led_task_set_state(LED_STATE_BLINK);
    print_led_state();
}

static void cmd_led_period(const command_t *command) {
    uint32_t period_ms;

    if (command->argc != 1 || !parse_u32(command->argv[0], &period_ms)) {
        printf("error: usage led_period <period_ms>\n");
        return;
    }

    if (!led_task_set_period_ms(period_ms)) {
        printf("error: period_ms must be greater than 0\n");
        return;
    }

    print_led_state();
}

static void cmd_button(const command_t *command) {
    printf("button: %s, presses %u\n",
           button_task_is_pressed() ? "pressed" : "released",
           (unsigned)button_task_get_press_count());
}

void cmd_calc_pi(const command_t *command) {
    uint64_t start_us = time_us_64();
    
    if (command->argc == 0) {
        pi_result = calc_pi(CALC_PI_TERMS);
    }
    else if (command->argc == 1) {
        uint32_t user_number_of_terms;
        bool parse_result;
        parse_result = parse_u32(command->argv[0], &user_number_of_terms);
        if (parse_result == false) {
            printf("error: usage calc_pi [terms]\n");
            return;
        }
        if (user_number_of_terms == 0) {
            printf("error: terms must be greater than 0\n");
            return;
        }
        pi_result = calc_pi(user_number_of_terms);
    } else {
        printf("error: usage calc_pi [terms]\n");
        return;
    }

    uint64_t spent_us = time_us_64() - start_us;

    printf("pi: %.9f\n", pi_result);
    printf("time: %llu ms\n", (unsigned long long)(spent_us / 1000));
}

void cmd_main_time_exec(const command_t *command) {
    printf("iteration avg %.2f us, max %u us\n", profiling_avg_us(), (unsigned)profiling_max_us());
}

void cmd_main_time_reset(const command_t *command) {
    profiling_reset_max();
    printf("max reset\n");
}

api_command_t api_commands[] = {
    { "info", "device passport", cmd_info },
    { "uptime", "time since reset", cmd_uptime },
    { "led_enable", "turn the LED on", cmd_led_enable },
    { "led_disable", "turn the LED off", cmd_led_disable },
    { "led_blink", "blink the LED", cmd_led_blink },
    { "led_period", "set blink period: led_period <period_ms>", cmd_led_period },
    { "button", "button state and press count", cmd_button },
    { "calc_pi", "calculate pi: calc_pi [terms]", cmd_calc_pi },
    { "main_time_exec", "superloop iteration: average and maximum", cmd_main_time_exec },
    { "main_time_reset", "reset maximum iteration", cmd_main_time_reset },
};

const uint api_command_count = sizeof(api_commands) / sizeof(api_commands[0]);

void api_handle(const command_t *command) {
    if (command->truncated == true) {
        printf("error: command longer than 63 characters or 4 arguments\n");
        return;
    } else if (strcmp(command->name, "help") == 0) {
        printf("%-16s %s\n", "help", "list of commands");
        for (uint32_t i = 0; i < api_command_count; i++) {
            printf("%-16s %s\n", api_commands[i].name, api_commands[i].help);
        }
        return;
    } else {
        for (uint32_t i = 0; i < api_command_count; i++) {
            if (strcmp(command->name, api_commands[i].name) == 0) {
                api_commands[i].callback(command);
                return;
            }
        }
    }
    
    printf("error: unknown command '%s', try help\n", command->name);
}
