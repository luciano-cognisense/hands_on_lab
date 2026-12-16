#include "lab_piano.h"
#include <stdatomic.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "controls.h"
#include "lab_display.h"
#include "lab_sound.h"
#include "act_piano.h"
static atomic_int tone_hz;
static const int *note_table;
static hol_canvas_t canvas;   // 76,8 KB de RAM interna; a placa nao usa PSRAM neste firmware
static piano_t piano;

static void audio_task(void *arg){
    (void)arg;
    for(;;) lab_sound_stream(atomic_load(&tone_hz)); // bloqueia ~6 ms no DMA
}
static uint16_t read_buttons(void){
    uint16_t v=0;
    for(int i=0;i<HOL_BUTTON_COUNT;i++)if(gpio_get_level(hol_button_gpio[i])==0)v|=1u<<i;
    return v;
}
static void video_task(void *arg){
    (void)arg;
    uint16_t raw=0,stable=0;int64_t changed=0,last=esp_timer_get_time(),drawn=0;
    for(;;){
        int64_t now=esp_timer_get_time();
        uint16_t sample=read_buttons();
        if(sample!=raw){raw=sample;changed=now;}
        if(now-changed>=10000)stable=raw;               // debounce de 10 ms
        int dt=(int)((now-last)/1000);
        if(dt>0){last+=dt*1000;atomic_store(&tone_hz,piano_update(&piano,stable,dt,note_table));}
        if(now-drawn>=33000){drawn=now;piano_render(&piano,&canvas);lab_display_present(canvas.px,hol_palette_rgb,C_COUNT);}
        vTaskDelay(1);
    }
}
esp_err_t lab_piano_start(const int *notes){
    note_table=notes;piano_init(&piano);
    if(xTaskCreatePinnedToCore(audio_task,"piano_audio",4096,NULL,6,NULL,1)!=pdPASS)return ESP_ERR_NO_MEM;
    if(xTaskCreatePinnedToCore(video_task,"piano_video",6144,NULL,4,NULL,1)!=pdPASS)return ESP_ERR_NO_MEM;
    return ESP_OK;
}
