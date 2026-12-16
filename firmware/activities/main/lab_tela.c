#include "lab_tela.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "controls.h"
#include "lab_display.h"
#include "lab_app.h"
#include "act_tela.h"
static tela_t tela;
static const char *source;
static uint32_t pal[C_COUNT];

static uint16_t read_buttons(void){
    uint16_t v=0;
    for(int i=0;i<HOL_BUTTON_COUNT;i++)if(gpio_get_level(hol_button_gpio[i])==0)v|=1u<<i;
    return v;
}
static void task(void *arg){
    (void)arg;
    uint16_t raw=read_buttons(),stable=raw;tela.held=raw;
    int64_t changed=0,last=esp_timer_get_time(),drawn=0;int marked=0,light=1;
    for(;;){
        int64_t now=esp_timer_get_time();
        uint16_t sample=read_buttons();
        if(sample!=raw){raw=sample;changed=now;}
        if(now-changed>=10000)stable=raw;               // debounce de 10 ms
        int dt=(int)((now-last)/1000);last+=dt*1000;
        tela_set_text(&tela,source);                    // o site pode salvar a qualquer momento
        tela_update(&tela,stable,dt);
        if(tela_backlight(&tela)!=light){light=!light;lab_display_backlight(light);}
        if(!marked&&tela_done(&tela)){marked=1;lab_app_mark_done(10+tela.mode-4);}
        if(now-drawn>=40000){drawn=now;tela_render(&tela,&lab_canvas);lab_display_present(lab_canvas.px,pal,C_COUNT);}
        vTaskDelay(1);
    }
}
esp_err_t lab_tela_start(int mode,const char *message){
    hol_block_palette(4,pal);
    source=message;
    tela_init(&tela,mode,message);
    return xTaskCreatePinnedToCore(task,"tela",6144,NULL,4,NULL,1)==pdPASS?ESP_OK:ESP_ERR_NO_MEM;
}
