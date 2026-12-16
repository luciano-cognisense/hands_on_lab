#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
esp_err_t lab_display_init(void);
void lab_display_fill(uint16_t rgb565);
void lab_display_text(const char *text, uint16_t fg, uint16_t bg);
void lab_display_grid(const uint8_t cells[32*24], int cursor);
void lab_display_present(const uint8_t *px,const uint32_t *palette_rgb,int colors);
void lab_display_gallery(int index);
uint16_t lab_rgb565(uint32_t rgb);
