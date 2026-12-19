#include "lab_vivo.h"
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_system.h"
#include "esp_flash.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "sdkconfig.h"
#include "controls.h"
#include "lab_display.h"
#include "lab_app.h"
#include "act_vivo.h"
static vivo_t vivo;
static uint32_t pal[C_COUNT];
static adc_oneshot_unit_handle_t adc;
static adc_cali_handle_t cali;

// Bateria 18650 por divisor 1:2 no ADC1 canal 4 (GPIO5), como no target do retro-go.
static void battery_init(void){
    adc_oneshot_unit_init_cfg_t unit={.unit_id=ADC_UNIT_1};
    if(adc_oneshot_new_unit(&unit,&adc)!=ESP_OK)return;
    adc_oneshot_chan_cfg_t ch={.atten=ADC_ATTEN_DB_12,.bitwidth=ADC_BITWIDTH_DEFAULT};
    if(adc_oneshot_config_channel(adc,ADC_CHANNEL_4,&ch)!=ESP_OK){adc_oneshot_del_unit(adc);adc=NULL;return;}
    adc_cali_curve_fitting_config_t cfg={.unit_id=ADC_UNIT_1,.chan=ADC_CHANNEL_4,.atten=ADC_ATTEN_DB_12,.bitwidth=ADC_BITWIDTH_DEFAULT};
    if(adc_cali_create_scheme_curve_fitting(&cfg,&cali)!=ESP_OK)cali=NULL;
}
static int battery_mv(void){
    if(!adc||!cali)return 0;
    int sum=0,n=0,raw,mv;
    for(int i=0;i<16;i++)if(adc_oneshot_read(adc,ADC_CHANNEL_4,&raw)==ESP_OK&&adc_cali_raw_to_voltage(cali,raw,&mv)==ESP_OK){sum+=mv;n++;}
    return n?sum*2/n:0;
}
static uint16_t read_buttons(void){
    uint16_t v=0;
    for(int i=0;i<HOL_BUTTON_COUNT;i++)if(gpio_get_level(hol_button_gpio[i])==0)v|=1u<<i;
    return v;
}
static void task(void *arg){
    (void)arg;
    uint16_t raw=read_buttons(),stable=raw;vivo.held=raw;
    int64_t changed=0,last=esp_timer_get_time(),drawn=0,measured=-2000000;int marked=0;
    for(;;){
        int64_t now=esp_timer_get_time();
        uint16_t sample=read_buttons();
        if(sample!=raw){raw=sample;changed=now;}
        if(now-changed>=10000)stable=raw;               // debounce de 10 ms
        int dt=(int)((now-last)/1000);last+=dt*1000;
        vivo_update(&vivo,stable,dt);
        if(now-measured>=1000000){
            measured=now;
            vivo.free_kb=(int)(esp_get_free_heap_size()/1024);
            if(vivo.mode==VIVO_ENERGY)vivo.bat_mv=battery_mv();
        }
        if(!marked&&vivo_done(&vivo)){marked=1;lab_app_mark_done(24+VIVO_ENERGY-vivo.mode);}
        if(now-drawn>=40000){
            drawn=now;
            uint32_t rgb=vivo_led_rgb(&vivo);
            pal[C_LED]=rgb;pal[C_LED_DIM]=(rgb>>2)&0x3f3f3f;
            vivo_render(&vivo,&lab_canvas);lab_display_present(lab_canvas.px,pal,C_COUNT);
        }
        vTaskDelay(1);
    }
}
esp_err_t lab_vivo_start(int mode,const uint32_t *colors,uint32_t blink_rgb,int on_ms,int off_ms){
    hol_block_palette(VIVO_ENERGY+1-mode,pal);          // 19: bloco 3, 20: bloco 2, 21: bloco 1
    vivo_init(&vivo,mode);
    memcpy(vivo.colors,colors,sizeof(vivo.colors));
    vivo.led_rgb=blink_rgb;vivo.on_ms=on_ms;vivo.off_ms=off_ms;
    vivo.mhz=CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ;
    uint32_t size=0;if(esp_flash_get_size(NULL,&size)==ESP_OK)vivo.flash_mb=(int)(size/(1024*1024));
    if(mode==VIVO_ENERGY)battery_init();
    return xTaskCreatePinnedToCore(task,"vivo",6144,NULL,4,NULL,1)==pdPASS?ESP_OK:ESP_ERR_NO_MEM;
}
