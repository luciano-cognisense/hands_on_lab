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
#include "act_som.h"
#include "lab_app.h"
#include "esp_random.h"
static atomic_int tone_hz;
static const int *note_table;
// O quadro (76,8 KB) e o lab_canvas, dividido com o launcher.
static union { piano_t piano; som_test_t test; som_map_t map; som_genius_t genius; } act;
static int scene;             // 9 teste, 10 sons, 11 piano, 12 genius

static int update(uint16_t buttons,int dt){
    if(scene==9)return test_update(&act.test,buttons,dt);
    if(scene==10)return map_update(&act.map,buttons,dt,note_table);
    if(scene==12)return genius_update(&act.genius,buttons,dt,note_table);
    return piano_update(&act.piano,buttons,dt,note_table);
}
static uint32_t som_pal[C_COUNT];
static void render(void){
    if(scene==9)test_render(&act.test,&lab_canvas);
    else if(scene==10)map_render(&act.map,&lab_canvas);
    else if(scene==12)genius_render(&act.genius,&lab_canvas);
    else piano_render(&act.piano,&lab_canvas);
}

static void audio_task(void *arg){
    (void)arg;
    for(;;) lab_sound_stream(atomic_load(&tone_hz)); // bloqueia ~6 ms no DMA
}
static uint16_t read_buttons(void){
    uint16_t v=0;
    for(int i=0;i<HOL_BUTTON_COUNT;i++)if(gpio_get_level(hol_button_gpio[i])==0)v|=1u<<i;
    return v;
}
static void check_done(uint16_t buttons){
    static uint16_t used; static int marked;
    used|=buttons;
    int keys=__builtin_popcount(used),bit=-1;
    if(scene==10&&keys>=5)bit=16;                         // 5.2: cinco botoes diferentes
    else if(scene==11&&keys>=8)bit=17;                    // 5.3: oito notas diferentes
    else if(scene==12&&act.genius.len>=4)bit=18;          // 5.4: tres rodadas certas
    if(bit>=0&&!marked){marked=1;lab_app_mark_done(bit);}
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
        if(dt>0){last+=dt*1000;atomic_store(&tone_hz,update(stable,dt));check_done(stable);}
        if(now-drawn>=33000){drawn=now;render();lab_display_present(lab_canvas.px,som_pal,C_COUNT);}
        vTaskDelay(1);
    }
}
esp_err_t lab_som_start(int mode,const int *notes){
    hol_block_palette(5,som_pal);
    note_table=notes;scene=mode;
    if(scene==9)test_init(&act.test);
    else if(scene==10)map_init(&act.map,notes);
    else if(scene==12)genius_init(&act.genius,esp_random());
    else piano_init(&act.piano);
    if(xTaskCreatePinnedToCore(audio_task,"som_audio",4096,NULL,6,NULL,1)!=pdPASS)return ESP_ERR_NO_MEM;
    if(xTaskCreatePinnedToCore(video_task,"som_video",6144,NULL,4,NULL,1)!=pdPASS)return ESP_ERR_NO_MEM;
    return ESP_OK;
}
