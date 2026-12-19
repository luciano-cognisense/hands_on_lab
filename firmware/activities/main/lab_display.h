#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
esp_err_t lab_display_init(void);
void lab_display_backlight(int on);
void lab_display_present(const uint8_t *px,const uint32_t *palette_rgb,int colors);
uint16_t lab_rgb565(uint32_t rgb);
