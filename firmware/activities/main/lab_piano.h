#pragma once
#include "esp_err.h"
// Atividades de som animadas (modos 9 a 12): tela e som em tarefas proprias;
// o laco principal segue atendendo o site.
esp_err_t lab_som_start(int mode,const int *notes);
