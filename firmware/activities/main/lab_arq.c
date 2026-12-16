#include "lab_arq.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "controls.h"
#include "lab_display.h"
#include "lab_storage.h"
#include "lab_app.h"
#include "act_arq.h"
static arq_t arq;
static nvs_handle_t nvs;

static uint16_t read_buttons(void){
    uint16_t v=0;
    for(int i=0;i<HOL_BUTTON_COUNT;i++)if(gpio_get_level(hol_button_gpio[i])==0)v|=1u<<i;
    return v;
}
static uint32_t arq_pal[C_COUNT];
static void task(void *arg){
    (void)arg;
    uint16_t raw=read_buttons(),stable=raw;arq.held=raw;
    int64_t changed=0,last=esp_timer_get_time(),drawn=0;int marked=0;
    for(;;){
        int64_t now=esp_timer_get_time();
        uint16_t sample=read_buttons();
        if(sample!=raw){raw=sample;changed=now;}
        if(now-changed>=10000)stable=raw;               // debounce de 10 ms
        int dt=(int)((now-last)/1000);last+=dt*1000;
        arq_set_site(&arq,lab_site_text);               // o site pode enviar a qualquer momento
        if(arq_update(&arq,stable,dt))arq_saved(&arq,lab_storage_save_console(nvs,arq.draft)==ESP_OK);
        // "Feita" automatica quando ha um sinal claro: SD lido (6.2), mensagem do site (6.4), texto salvo (6.5)
        int bit=arq.mode==14&&arq.sd_present?20:arq.mode==16&&arq.received?22:arq.mode==17&&arq.status==1?23:-1;
        if(bit>=0&&!marked){marked=1;lab_app_mark_done(bit);}
        if(now-drawn>=50000){drawn=now;arq_render(&arq,&lab_canvas);lab_display_present(lab_canvas.px,arq_pal,C_COUNT);}
        vTaskDelay(1);
    }
}
esp_err_t lab_arq_start(int mode,nvs_handle_t storage){
    hol_block_palette(6,arq_pal);
    nvs=storage;
    if(mode==14||mode==15)lab_storage_try_sd();
    arq_init(&arq,mode,lab_site_text,lab_console_text,lab_sd_present,lab_sd_text);
    return xTaskCreatePinnedToCore(task,"arq",6144,NULL,4,NULL,1)==pdPASS?ESP_OK:ESP_ERR_NO_MEM;
}
