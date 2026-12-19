#pragma once
#include "esp_err.h"
#include "nvs.h"
// Atividades do bloco 6 animadas (modos 13 a 17), em tarefa propria.
esp_err_t lab_arq_start(int mode,nvs_handle_t storage);
