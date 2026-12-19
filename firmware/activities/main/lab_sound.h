#pragma once
#include "esp_err.h"
esp_err_t lab_sound_init(void);
void lab_sound_tone(int frequency_hz,int duration_ms);
void lab_sound_stop(void);
void lab_sound_stream(int hz);
