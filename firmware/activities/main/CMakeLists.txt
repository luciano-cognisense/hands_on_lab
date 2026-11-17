idf_component_register(SRCS "main.c" "led_strip_encoder.c" "controls.c" "lab_display.c" "lab_sound.c" INCLUDE_DIRS "." REQUIRES driver nvs_flash json esp_timer)
