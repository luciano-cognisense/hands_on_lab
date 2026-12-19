#pragma once
#include <stdint.h>
#include "esp_err.h"
#include "hol_gfx.h"
extern hol_canvas_t lab_canvas;           // quadro unico, dividido por launcher e atividades
int  lab_app_boot(int saved_mode);        // decide o modo deste boot
esp_err_t lab_app_start(void);            // launcher do Laboratorio (modo 18)
esp_err_t lab_app_watch_exit(void);       // SELECT+START volta ao launcher
void lab_app_mark_done(int bit);
