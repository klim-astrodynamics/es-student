#pragma once

#include <stdint.h>

#define DEVICE_NAME "es-firmware-template"
#define FIRMWARE_VERSION "1.2.0"
#define DEVICE_PROJECT "231-firmware-template"
#define DEVICE_REPO "https://github.com/klimastrodynamics/es-student"

#ifndef DEVICE_BOARD
#define DEVICE_BOARD "unknown"
#endif

void device_info(void);