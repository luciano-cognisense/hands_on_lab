idf_component_register(SRCS "main.c" "led_strip_encoder.c" "controls.c" "lab_display.c" "lab_sound.c" "lab_storage.c" "lab_piano.c" "../core/hol_gfx.c" "../core/act_piano.c" INCLUDE_DIRS "." "../core" REQUIRES driver nvs_flash json esp_timer fatfs sdmmc)
# Desenho por pixel precisa de otimizacao mesmo no build de depuracao.
set_source_files_properties("../core/hol_gfx.c" "../core/act_piano.c" "lab_display.c" PROPERTIES COMPILE_OPTIONS "-O2")
