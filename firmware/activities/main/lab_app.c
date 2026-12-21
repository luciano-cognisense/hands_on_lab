#include "lab_app.h"
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_attr.h"
#include "esp_system.h"
#include "esp_ota_ops.h"
#include "esp_timer.h"
#include "nvs.h"
#include "controls.h"
#include "lab_display.h"
#include "lab_menu.h"

#define NAV_MAGIC 0x484f4c31u
// Sobrevive ao esp_restart(), mas nao a desligar ou ao botao reset: ai o splash volta.
static RTC_NOINIT_ATTR struct { uint32_t magic; int32_t run, block, row; } nav;
static bool from_lab, resume;
hol_canvas_t lab_canvas;

int lab_app_boot(int saved_mode){
    if(saved_mode!=HOL_LAB){nav.magic=0;return saved_mode;}
    if(esp_reset_reason()==ESP_RST_SW&&nav.magic==NAV_MAGIC){
        int run=nav.run;nav.run=-1;
        if(run>=HOL_DISPLAY_TEST&&run<=HOL_LIVE_ENERGY&&run!=HOL_LAB){from_lab=true;return run;}
        resume=true;
    }else nav.magic=0;
    return HOL_LAB;
}
static uint32_t load_done(void){
    nvs_handle_t h;uint32_t v=0;
    if(nvs_open("hol_activity",NVS_READONLY,&h)==ESP_OK){nvs_get_u32(h,"done",&v);nvs_close(h);}
    return v&((1u<<LAB_ACTIVITIES)-1);
}
static void save_done(uint32_t v){
    nvs_handle_t h;
    if(nvs_open("hol_activity",NVS_READWRITE,&h)!=ESP_OK)return;
    if(nvs_set_u32(h,"done",v)==ESP_OK)nvs_commit(h);
    nvs_close(h);
}
void lab_app_mark_done(int bit){
    uint32_t v=load_done();
    if(!(v&(1u<<bit)))save_done(v|(1u<<bit));
}
static uint16_t read_buttons(void){
    uint16_t v=0;
    for(int i=0;i<HOL_BUTTON_COUNT;i++)if(gpio_get_level(hol_button_gpio[i])==0)v|=1u<<i;
    return v;
}
static void return_to_launcher(void){
    const esp_partition_t *p=esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_ANY,"launcher");
    if(p && esp_ota_set_boot_partition(p)==ESP_OK){nav.magic=0;esp_restart();}
}
static void menu_task(void *arg){
    (void)arg;
    static lab_menu_t menu;
    uint16_t raw=read_buttons(),stable=raw;int64_t changed=0,last=esp_timer_get_time();
    lab_menu_init(&menu,load_done(),stable);
    if(resume)lab_menu_resume(&menu,nav.block,nav.row);
    int dirty=1; int exit_held=0;
    for(;;){
        // Require release after entry and then a deliberate 1.5 second hold.
        static bool released=false;
        const uint16_t combo=(1u<<6)|(1u<<7);
        uint16_t keys=read_buttons();
        if((keys&combo)!=combo)released=true;
        exit_held=released && (keys&combo)==combo ? exit_held+1 : 0;
        if(exit_held>=150){return_to_launcher();exit_held=0;}
        int64_t now=esp_timer_get_time();
        uint16_t sample=read_buttons();
        if(sample!=raw){raw=sample;changed=now;}
        bool edge=now-changed>=10000&&stable!=raw;       // debounce de 10 ms
        if(edge)stable=raw;
        int dt=(int)((now-last)/1000);last+=dt*1000;
        lab_view_t before=menu.view;
        lab_action_t a=lab_menu_update(&menu,stable,dt);
        if(a==LAB_SAVE)save_done(menu.done);
        if(a==LAB_RUN){
            nav.magic=NAV_MAGIC;nav.block=menu.block;nav.row=menu.row;
            nav.run=lab_menu_mode(menu.block,menu.row);
            esp_restart();
        }
        if(edge||menu.view!=before)dirty=1;
        if(dirty){lab_menu_render(&menu,&lab_canvas);lab_display_present(lab_canvas.px,lab_palette,LAB_COLORS);dirty=0;}
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
static void exit_task(void *arg){
    (void)arg;
    const uint16_t combo=(1u<<6)|(1u<<7);                 // SELECT + START
    int held=0;
    for(;;){
        held=(read_buttons()&combo)==combo?held+1:0;
        if(held>=30){nav.magic=NAV_MAGIC;nav.run=-1;esp_restart();}   // 1,5 s
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
esp_err_t lab_app_start(void){
    return xTaskCreate(menu_task,"lab_menu",6144,NULL,4,NULL)==pdPASS?ESP_OK:ESP_ERR_NO_MEM;
}
esp_err_t lab_app_watch_exit(void){
    if(!from_lab)return ESP_OK;
    return xTaskCreate(exit_task,"lab_exit",3072,NULL,7,NULL)==pdPASS?ESP_OK:ESP_ERR_NO_MEM;
}
