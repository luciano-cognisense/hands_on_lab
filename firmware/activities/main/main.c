#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/rmt_tx.h"
#include "driver/gpio.h"
#include "controls.h"
#include "driver/usb_serial_jtag.h"
#include "driver/uart.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "esp_mac.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "cJSON.h"
#include "led_strip_encoder.h"
#include "lab_display.h"
#include "lab_sound.h"
#include "lab_storage.h"
#include "lab_piano.h"

// GPIO48 is shared: LED modes 0-3 require the display disconnected; modes 4-12 never initialize RMT.
typedef struct { char color[8]; int on_ms; int off_ms; } blink_t;
static blink_t blink = {"#26c8af",500,500};
static hol_mode_t mode=HOL_BLINK;
static uint8_t selected_mode=0;
static char message[65]="HANDS ON LAB";
static uint8_t drawing[32*24];
static int cursor=0, sequence_color=0, gallery_index=0;
static int note_map[10]={262,294,330,349,392,440,494,523,587,659};
static uint8_t genius[16];
static int genius_length=1,genius_step=0;
static bool peripherals_ready=false;
static void genius_play(void){
    static const uint32_t color[]={0xf43f5e,0x22c55e,0x3b82f6,0xfacc15};
    for(int i=0;i<genius_length;i++){
        int button=genius[i];lab_display_fill(lab_rgb565(color[button]));
        static const int action[]={4,5,9,8};lab_sound_tone(note_map[action[button]],180);lab_display_fill(lab_rgb565(0x111827));
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

static uint32_t colors[HOL_COLOR_COUNT]={0xff0000,0xff8000,0xffff00,0x00ff00,0x0000ff,0x8000ff,0xff00ff,0x00ffff,0xffffff,0x808080,0xffffff,0x00ff00,0xff0000};
static uint32_t shown_color=0;
static uint32_t color_from_text(const char *s){return (uint32_t)strtoul(s+1,NULL,16);}
static void color_text(uint32_t value,char out[8]){snprintf(out,8,"#%06lx",(unsigned long)(value&0xffffff));}

static nvs_handle_t storage;
static char boot_id[33];
static char device_id[13];
static rmt_channel_handle_t channel;
static rmt_encoder_handle_t encoder;
static bool valid_color(const char *s) {
    if (!s || strlen(s)!=7 || s[0]!='#') return false;
    for (int i=1;i<7;i++) if (!isxdigit((unsigned char)s[i])) return false;
    return true;
}
static bool valid_time(const cJSON *v) { return cJSON_IsNumber(v) && v->valuedouble==v->valueint && v->valueint>=100 && v->valueint<=5000; }
static void pixel(bool lit) {
    if (!channel) return;
    unsigned long rgb=mode==HOL_BLINK?color_from_text(blink.color):shown_color;
    // Conservative prototype brightness cap: 1/8; validate on physical kit.
    uint8_t grb[3]={lit?((rgb>>8)&255)/8:0,lit?((rgb>>16)&255)/8:0,lit?(rgb&255)/8:0};
    rmt_transmit_config_t tx={0};
    ESP_ERROR_CHECK(rmt_transmit(channel,encoder,grb,sizeof(grb),&tx));
    ESP_ERROR_CHECK(rmt_tx_wait_all_done(channel,100));
}
static void command(char *line, bool from_uart) {
    cJSON *req=cJSON_Parse(line); if (!req) return;
    cJSON *id=cJSON_GetObjectItemCaseSensitive(req,"id"), *protocol=cJSON_GetObjectItemCaseSensitive(req,"protocol"), *cmd=cJSON_GetObjectItemCaseSensitive(req,"command");
    if (!cJSON_IsNumber(id)) { cJSON_Delete(req); return; }
    cJSON *reply=cJSON_CreateObject(), *result=NULL; const char *error=NULL;
    cJSON_AddNumberToObject(reply,"protocol",1); cJSON_AddNumberToObject(reply,"id",id->valuedouble);
    if (!cJSON_IsNumber(protocol) || protocol->valuedouble!=1 || !cJSON_IsString(cmd)) error="Invalid protocol";
    else if (!strcmp(cmd->valuestring,"hello")) result=cJSON_Parse("{\"protocol\":1,\"firmware\":\"hol-activities\",\"board\":\"v1b\",\"version\":\"0.4.0\",\"capabilities\":[\"blink\",\"controls\",\"display\",\"sound\",\"storage\"]}");
    else if (!strcmp(cmd->valuestring,"blink.get")) {
        result=cJSON_CreateObject(); cJSON_AddStringToObject(result,"color",blink.color); cJSON_AddNumberToObject(result,"onMs",blink.on_ms); cJSON_AddNumberToObject(result,"offMs",blink.off_ms);
    } else if (!strcmp(cmd->valuestring,"blink.set")) {
        cJSON *p=cJSON_GetObjectItemCaseSensitive(req,"params"), *color=cJSON_GetObjectItemCaseSensitive(p,"color"), *on=cJSON_GetObjectItemCaseSensitive(p,"onMs"), *off=cJSON_GetObjectItemCaseSensitive(p,"offMs");
        if (!cJSON_IsString(color) || !valid_color(color->valuestring) || !valid_time(on) || !valid_time(off)) error="Invalid blink parameters";
        else {
            blink_t next={0}; strcpy(next.color,color->valuestring); for(int i=1;i<7;i++) next.color[i]=tolower((unsigned char)next.color[i]); next.on_ms=on->valueint; next.off_ms=off->valueint;
            esp_err_t err=nvs_set_blob(storage,"blink",&next,sizeof(next)); if(err==ESP_OK) err=nvs_commit(storage);
            if(err!=ESP_OK) error="Persistence failed"; else { blink=next; result=cJSON_Parse("{\"persisted\":true}"); }
        }
    } else if (!strcmp(cmd->valuestring,"activity.get")) {
        result=cJSON_CreateObject();cJSON_AddNumberToObject(result,"mode",selected_mode);cJSON_AddNumberToObject(result,"activeMode",mode);
    } else if (!strcmp(cmd->valuestring,"activity.set")) {
        cJSON *p=cJSON_GetObjectItemCaseSensitive(req,"params"),*m=cJSON_GetObjectItemCaseSensitive(p,"mode");
        if(!cJSON_IsNumber(m)||m->valuedouble!=m->valueint||m->valueint<0||m->valueint>17)error="Invalid activity";
        else {uint8_t next=(uint8_t)m->valueint;esp_err_t err=nvs_set_u8(storage,"mode",next);if(err==ESP_OK)err=nvs_commit(storage);if(err!=ESP_OK)error="Persistence failed";else{selected_mode=next;result=cJSON_Parse("{\"persisted\":true,\"rebootRequired\":true}");}}
    } else if (!strcmp(cmd->valuestring,"controls.get")) {
        result=cJSON_CreateObject();cJSON *list=cJSON_AddArrayToObject(result,"colors");char value[8];for(int i=0;i<HOL_COLOR_COUNT;i++){color_text(colors[i],value);cJSON_AddItemToArray(list,cJSON_CreateString(value));}
    } else if (!strcmp(cmd->valuestring,"controls.set")) {
        cJSON *p=cJSON_GetObjectItemCaseSensitive(req,"params"),*list=cJSON_GetObjectItemCaseSensitive(p,"colors");uint32_t next[HOL_COLOR_COUNT];bool valid=cJSON_IsArray(list)&&cJSON_GetArraySize(list)==HOL_COLOR_COUNT;
        for(int i=0;valid&&i<HOL_COLOR_COUNT;i++){cJSON *item=cJSON_GetArrayItem(list,i);valid=cJSON_IsString(item)&&valid_color(item->valuestring);if(valid)next[i]=color_from_text(item->valuestring);}
        if(!valid)error="Invalid button colors";else{esp_err_t err=nvs_set_blob(storage,"colors",next,sizeof(next));if(err==ESP_OK)err=nvs_commit(storage);if(err!=ESP_OK)error="Persistence failed";else{memcpy(colors,next,sizeof(next));result=cJSON_Parse("{\"persisted\":true}");}}
    } else if (!strcmp(cmd->valuestring,"display.get")) {
        result=cJSON_CreateObject();cJSON_AddStringToObject(result,"message",message);
    } else if (!strcmp(cmd->valuestring,"display.set")) {
        cJSON *p=cJSON_GetObjectItemCaseSensitive(req,"params"),*v=cJSON_GetObjectItemCaseSensitive(p,"message");
        bool valid=cJSON_IsString(v)&&strlen(v->valuestring)<=64;
        for(const char *c=valid?v->valuestring:"";*c;c++)if((unsigned char)*c<32||(unsigned char)*c>126)valid=false;
        if(!valid)error="Invalid display message";else{esp_err_t err=nvs_set_str(storage,"message",v->valuestring);if(err==ESP_OK)err=nvs_commit(storage);if(err!=ESP_OK)error="Persistence failed";else{strcpy(message,v->valuestring);if(mode==6&&peripherals_ready)lab_display_text(message,lab_rgb565(0xffffff),lab_rgb565(0x111827));result=cJSON_Parse("{\"persisted\":true}");}}
    } else if (!strcmp(cmd->valuestring,"sound.get")) {
        result=cJSON_CreateObject();cJSON *a=cJSON_AddArrayToObject(result,"notes");for(int i=0;i<10;i++)cJSON_AddItemToArray(a,cJSON_CreateNumber(note_map[i]));
    } else if (!strcmp(cmd->valuestring,"sound.set")) {
        cJSON *p=cJSON_GetObjectItemCaseSensitive(req,"params"),*a=cJSON_GetObjectItemCaseSensitive(p,"notes");int next[10];bool valid=cJSON_IsArray(a)&&cJSON_GetArraySize(a)==10;
        for(int i=0;valid&&i<10;i++){cJSON *v=cJSON_GetArrayItem(a,i);valid=cJSON_IsNumber(v)&&v->valuedouble==v->valueint&&v->valueint>=100&&v->valueint<=2000;if(valid)next[i]=v->valueint;}
        if(!valid)error="Invalid notes";else{esp_err_t err=nvs_set_blob(storage,"notes",next,sizeof(next));if(err==ESP_OK)err=nvs_commit(storage);if(err!=ESP_OK)error="Persistence failed";else{memcpy(note_map,next,sizeof(next));result=cJSON_Parse("{\"persisted\":true}");}}
    } else if (!strcmp(cmd->valuestring,"storage.get")) {
        result=cJSON_CreateObject();cJSON_AddStringToObject(result,"siteMessage",lab_site_text);cJSON_AddStringToObject(result,"consoleMessage",lab_console_text);cJSON_AddBoolToObject(result,"sdChecked",lab_sd_checked);cJSON_AddBoolToObject(result,"sdPresent",lab_sd_present);cJSON_AddStringToObject(result,"sdText",lab_sd_text);
    } else if (!strcmp(cmd->valuestring,"storage.site.set")) {
        cJSON *p=cJSON_GetObjectItemCaseSensitive(req,"params"),*value=cJSON_GetObjectItemCaseSensitive(p,"message");
        if(!cJSON_IsString(value)||!lab_storage_valid_text(value->valuestring))error="Invalid storage message";
        else{esp_err_t err=lab_storage_save_site(storage,value->valuestring);if(err!=ESP_OK)error="Persistence failed";else{if((mode==13||mode==16)&&peripherals_ready)lab_display_text(lab_site_text,lab_rgb565(0xffffff),lab_rgb565(0x111827));result=cJSON_Parse("{\"persisted\":true}");}}
    } else error="Unknown command";
    if(result && cJSON_IsString(cmd) && !strcmp(cmd->valuestring,"hello")) { cJSON_AddStringToObject(result,"bootId",boot_id); cJSON_AddStringToObject(result,"deviceId",device_id); }
    cJSON_AddBoolToObject(reply,"ok",!error);
    if(error) cJSON_AddStringToObject(reply,"error",error); else cJSON_AddItemToObject(reply,"result",result);
    char *output=cJSON_PrintUnformatted(reply);
    if(output) { if(from_uart){uart_write_bytes(UART_NUM_0,output,strlen(output));uart_write_bytes(UART_NUM_0,"\n",1);}else{usb_serial_jtag_write_bytes(output,strlen(output),pdMS_TO_TICKS(100));usb_serial_jtag_write_bytes("\n",1,pdMS_TO_TICKS(100));}free(output); }
    cJSON_Delete(reply); cJSON_Delete(req);
}
void app_main(void) {
    uint8_t mac[6]; ESP_ERROR_CHECK(esp_read_mac(mac, ESP_MAC_WIFI_STA));
    snprintf(device_id,sizeof(device_id),"%02x%02x%02x%02x%02x%02x",mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);
    uint32_t nonce[4]; esp_fill_random(nonce,sizeof(nonce));
    snprintf(boot_id,sizeof(boot_id),"%08lx%08lx%08lx%08lx",(unsigned long)nonce[0],(unsigned long)nonce[1],(unsigned long)nonce[2],(unsigned long)nonce[3]);
    ESP_ERROR_CHECK(nvs_flash_init()); // Never erase existing NVS on initialization failure.
    ESP_ERROR_CHECK(nvs_open("hol_activity",NVS_READWRITE,&storage));
    blink_t saved={0}; size_t size=sizeof(saved);
    if(nvs_get_blob(storage,"blink",&saved,&size)==ESP_OK && size==sizeof(saved) && saved.color[7]==0 && valid_color(saved.color) && saved.on_ms>=100 && saved.on_ms<=5000 && saved.off_ms>=100 && saved.off_ms<=5000) blink=saved;
    lab_storage_load(storage);
    uint8_t saved_mode=0;if(nvs_get_u8(storage,"mode",&saved_mode)==ESP_OK && saved_mode<=17)mode=(hol_mode_t)saved_mode;selected_mode=mode;
    size_t msg_size=sizeof(message);nvs_get_str(storage,"message",message,&msg_size);
    size_t notes_size=sizeof(note_map);int saved_notes[10];if(nvs_get_blob(storage,"notes",saved_notes,&notes_size)==ESP_OK&&notes_size==sizeof(saved_notes)){bool valid=true;for(int i=0;i<10;i++)if(saved_notes[i]<100||saved_notes[i]>2000)valid=false;if(valid)memcpy(note_map,saved_notes,sizeof(note_map));}
    uint32_t saved_colors[HOL_COLOR_COUNT];size_t colors_size=sizeof(saved_colors);if(nvs_get_blob(storage,"colors",saved_colors,&colors_size)==ESP_OK && colors_size==sizeof(saved_colors)){for(int i=0;i<HOL_COLOR_COUNT;i++)if(saved_colors[i]>0xffffff)saved_colors[i]=colors[i];memcpy(colors,saved_colors,sizeof(colors));}
    gpio_config_t buttons={.pin_bit_mask=0,.mode=GPIO_MODE_INPUT,.pull_up_en=GPIO_PULLUP_ENABLE,.pull_down_en=GPIO_PULLDOWN_DISABLE,.intr_type=GPIO_INTR_DISABLE};
    for(int i=0;i<HOL_BUTTON_COUNT;i++){buttons.pin_bit_mask|=1ULL<<hol_button_gpio[i];}
    ESP_ERROR_CHECK(gpio_config(&buttons));
    if(mode<=HOL_COMBOS){
        rmt_tx_channel_config_t config={.clk_src=RMT_CLK_SRC_DEFAULT,.gpio_num=48,.mem_block_symbols=64,.resolution_hz=10000000,.trans_queue_depth=4};
        ESP_ERROR_CHECK(rmt_new_tx_channel(&config,&channel));
        led_strip_encoder_config_t enc={.resolution=10000000};ESP_ERROR_CHECK(rmt_new_led_strip_encoder(&enc,&encoder));ESP_ERROR_CHECK(rmt_enable(channel));
        shown_color=color_from_text(blink.color);
        for(int i=0;i<3;i++){pixel(true);vTaskDelay(pdMS_TO_TICKS(150));pixel(false);vTaskDelay(pdMS_TO_TICKS(150));}
        shown_color=0;
    }else{
        ESP_ERROR_CHECK(lab_display_init());
        peripherals_ready=true;
        if(mode==4)lab_display_gallery(0);
        else if(mode==5)lab_display_fill(lab_rgb565(0x1d4ed8));
        else if(mode==6)lab_display_text(message,lab_rgb565(0xffffff),lab_rgb565(0x111827));
        else if(mode==7)lab_display_grid(drawing,cursor);
        else if(mode==8)lab_display_gallery(0);
        else if(mode==13||mode==16)lab_display_text(lab_site_text,lab_rgb565(0xffffff),lab_rgb565(0x111827));
        else if(mode==14||mode==15){
            lab_storage_try_sd();
            char screen[160];
            if(mode==14)snprintf(screen,sizeof(screen),"%s",lab_sd_present?(lab_sd_text[0]?lab_sd_text:"SD PRESENTE"):"SEM SD");
            else snprintf(screen,sizeof(screen),"INTERNO\n%.48s\n%s\n%.48s",lab_site_text,lab_sd_present?"SD":"SEM SD",lab_sd_text);
            lab_display_text(screen,lab_rgb565(0xffffff),lab_rgb565(0x111827));
        }
        else if(mode==17)lab_storage_keyboard_draw();
        else if(mode!=HOL_SOUND_PIANO)lab_display_text("SOM",lab_rgb565(0xffffff),lab_rgb565(0x111827));
        if(mode>=9 && mode<=12){ESP_ERROR_CHECK(lab_sound_init());if(mode==9){lab_sound_tone(440,180);lab_sound_tone(660,180);}if(mode==HOL_SOUND_PIANO)ESP_ERROR_CHECK(lab_piano_start(note_map));}
        if(mode==12){for(int i=0;i<16;i++)genius[i]=esp_random()%4;genius_play();}
    }
    usb_serial_jtag_driver_config_t usb=USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&usb));
    uart_config_t serial={.baud_rate=115200,.data_bits=UART_DATA_8_BITS,.parity=UART_PARITY_DISABLE,.stop_bits=UART_STOP_BITS_1,.flow_ctrl=UART_HW_FLOWCTRL_DISABLE,.source_clk=UART_SCLK_DEFAULT};
    ESP_ERROR_CHECK(uart_driver_install(UART_NUM_0,2048,2048,0,NULL,0));
    ESP_ERROR_CHECK(uart_param_config(UART_NUM_0,&serial));
    ESP_ERROR_CHECK(uart_set_pin(UART_NUM_0,43,44,UART_PIN_NO_CHANGE,UART_PIN_NO_CHANGE));
    char line[2][512]; size_t used[2]={0,0}; bool discard[2]={false,false}, lit=false; int64_t deadline=0;uint16_t raw=0,stable=0;int64_t changed=0;int selected=-1;
    while(true) {
        int64_t now=esp_timer_get_time();
        if(mode==HOL_BLINK){if(now>=deadline){lit=!lit;pixel(lit);deadline=now+(int64_t)(lit?blink.on_ms:blink.off_ms)*1000;}}
        else{
            uint16_t sample=0;for(int i=0;i<HOL_BUTTON_COUNT;i++)if(gpio_get_level(hol_button_gpio[i])==0)sample|=1u<<i;
            if(sample!=raw){raw=sample;changed=now;}
            if(now-changed>=30000 && stable!=raw){stable=raw;}
            int choice=hol_pick_button(stable,mode);
            if(mode==HOL_SOUND_PIANO){/* tratado em lab_piano.c */}
            else if(mode>=4){
                int press=hol_pick_button(stable,HOL_BUTTON_COLORS);
                if(press!=selected){selected=press;if(press>=0){
                    if(mode==5 && (press==0||press==3)){sequence_color=(sequence_color+(press==3?1:5))%6;static const uint32_t p[]={0xf43f5e,0xf97316,0xfacc15,0x22c55e,0x3b82f6,0xa855f7};lab_display_fill(lab_rgb565(p[sequence_color]));}
                    else if(mode==7){if(press==0&&cursor%32)cursor--;if(press==3&&cursor%32<31)cursor++;if(press==2&&cursor>=32)cursor-=32;if(press==1&&cursor<32*23)cursor+=32;if(press==4)drawing[cursor]=1;if(press==5)drawing[cursor]=0;lab_display_grid(drawing,cursor);}
                    else if(mode==8&&(press==0||press==3)){gallery_index=(gallery_index+(press==3?1:2))%3;lab_display_gallery(gallery_index);}
                    else if(mode==10){lab_sound_tone(note_map[press],180);}
                    else if(mode==17)lab_storage_keyboard_button(press,storage);
                    else if(mode==12&&(press==4||press==5||press==9||press==8)){int action=press==4?0:press==5?1:press==9?2:3;if(action==genius[genius_step]){genius_step++;if(genius_step==genius_length){genius_length=genius_length<16?genius_length+1:1;genius_step=0;lab_display_text("CERTO",lab_rgb565(0x22c55e),lab_rgb565(0x111827));vTaskDelay(pdMS_TO_TICKS(350));genius_play();}}else{genius_length=1;genius_step=0;lab_display_text("TENTE DE NOVO",lab_rgb565(0xf43f5e),lab_rgb565(0x111827));vTaskDelay(pdMS_TO_TICKS(350));genius_play();}lab_sound_tone(note_map[press],120);}
                }}
            }else if(choice!=selected){
                // Wait for the second button so a combo takes priority over a single press.
                if(choice<0 || mode!=HOL_COMBOS || now-changed>=100000){selected=choice;if(choice>=0){shown_color=mode==HOL_RANDOM?hol_random_color(esp_random()):colors[choice];pixel(true);}else if(mode!=HOL_RANDOM){shown_color=0;pixel(false);}}
            }
        }
        for(int source=0;source<2;source++){
            char ch;int count=source==0?usb_serial_jtag_read_bytes(&ch,1,pdMS_TO_TICKS(1)):uart_read_bytes(UART_NUM_0,&ch,1,0);
            if(count==1){if(ch=='\n'){if(!discard[source]){line[source][used[source]]=0;command(line[source],source==1);}used[source]=0;discard[source]=false;}else if(used[source]<sizeof(line[source])-1&&!discard[source])line[source][used[source]++]=ch;else discard[source]=true;}
        }
    }
}
