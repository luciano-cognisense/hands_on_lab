#pragma once
#include <stdbool.h>
#include "esp_err.h"
#include "nvs.h"
#define LAB_TEXT_MAX 64
extern char lab_site_text[LAB_TEXT_MAX+1];
extern char lab_console_text[LAB_TEXT_MAX+1];
extern bool lab_sd_present;
extern bool lab_sd_checked;
extern char lab_sd_text[LAB_TEXT_MAX+1];
void lab_storage_load(nvs_handle_t handle);
esp_err_t lab_storage_save_site(nvs_handle_t handle,const char *text);
esp_err_t lab_storage_save_console(nvs_handle_t handle,const char *text);
bool lab_storage_valid_text(const char *text);
void lab_storage_try_sd(void);
void lab_storage_keyboard_button(int button,nvs_handle_t handle);
void lab_storage_keyboard_draw(void);
