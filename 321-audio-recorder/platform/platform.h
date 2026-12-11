#pragma once

#include <stdbool.h>
#include <stdint.h>

void platform_init(void);
void platform_led_set(bool on);
// Период между переключениями светодиода, от 10 до 60000 мс.
bool platform_blink_start(uint32_t period_ms);
// Гасит светодиод и возвращает число переключений с запуска.
uint32_t platform_blink_stop(void);
bool platform_button_read(void);
void platform_charge_set(bool on);
float platform_voltage_read(void);
float platform_temp_read(void);
