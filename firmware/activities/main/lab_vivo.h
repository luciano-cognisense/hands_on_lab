#pragma once
#include <stdint.h>
#include "esp_err.h"
// Telas "ao vivo" dos blocos 1 a 3 (modos 19 a 21).
esp_err_t lab_vivo_start(int mode,const uint32_t *colors,uint32_t blink_rgb,int on_ms,int off_ms);
