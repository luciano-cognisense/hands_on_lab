#include "lab_storage.h"
#include "lab_display.h"
#include <stdio.h>
#include <string.h>
#include "driver/spi_common.h"
#include "driver/sdspi_host.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
char lab_site_text[LAB_TEXT_MAX+1]="HANDS ON LAB";
char lab_console_text[LAB_TEXT_MAX+1]="";
bool lab_sd_present=false;
bool lab_sd_checked=false;
char lab_sd_text[LAB_TEXT_MAX+1]="";
static int key=0;
static char draft[LAB_TEXT_MAX+1];
bool lab_storage_valid_text(const char *text){if(!text)return false;size_t n=strlen(text);if(n>LAB_TEXT_MAX)return false;for(size_t i=0;i<n;i++)if((unsigned char)text[i]<32||(unsigned char)text[i]>126)return false;return true;}
void lab_storage_load(nvs_handle_t h){size_t n=sizeof(lab_site_text);if(nvs_get_str(h,"site_text",lab_site_text,&n)!=ESP_OK)strcpy(lab_site_text,"HANDS ON LAB");n=sizeof(lab_console_text);if(nvs_get_str(h,"console_text",lab_console_text,&n)!=ESP_OK)lab_console_text[0]=0;if(!lab_storage_valid_text(lab_site_text))strcpy(lab_site_text,"HANDS ON LAB");if(!lab_storage_valid_text(lab_console_text))lab_console_text[0]=0;strcpy(draft,lab_console_text);}
static esp_err_t save(nvs_handle_t h,const char *key_name,const char *value,char *target){if(!lab_storage_valid_text(value))return ESP_ERR_INVALID_ARG;esp_err_t e=nvs_set_str(h,key_name,value);if(e==ESP_OK)e=nvs_commit(h);if(e==ESP_OK)strcpy(target,value);return e;}
esp_err_t lab_storage_save_site(nvs_handle_t h,const char *text){return save(h,"site_text",text,lab_site_text);}
esp_err_t lab_storage_save_console(nvs_handle_t h,const char *text){return save(h,"console_text",text,lab_console_text);}
void lab_storage_try_sd(void){
 lab_sd_checked=true;
 spi_bus_config_t bus={.mosi_io_num=11,.miso_io_num=9,.sclk_io_num=13,.quadwp_io_num=-1,.quadhd_io_num=-1,.max_transfer_sz=4096};
 if(spi_bus_initialize(SPI3_HOST,&bus,SPI_DMA_CH_AUTO)!=ESP_OK)return;
 sdmmc_host_t host=SDSPI_HOST_DEFAULT();host.slot=SPI3_HOST;
 sdspi_device_config_t slot=SDSPI_DEVICE_CONFIG_DEFAULT();slot.gpio_cs=10;slot.host_id=SPI3_HOST;
 esp_vfs_fat_sdmmc_mount_config_t cfg={.format_if_mount_failed=false,.max_files=2,.allocation_unit_size=0};sdmmc_card_t *card=NULL;
 if(esp_vfs_fat_sdspi_mount("/sd",&host,&slot,&cfg,&card)!=ESP_OK)return;
 lab_sd_present=true;
 FILE *f=fopen("/sd/test.txt","rb");if(f){size_t n=fread(lab_sd_text,1,LAB_TEXT_MAX,f);lab_sd_text[n]=0;fclose(f);for(size_t i=0;i<n;i++)if((unsigned char)lab_sd_text[i]<32||(unsigned char)lab_sd_text[i]>126)lab_sd_text[i]=' ';}
}
void lab_storage_keyboard_draw(void){char screen[180];snprintf(screen,sizeof(screen),"MENSAGEM\n%s\nLETRA %c\nA ESCOLHE\nB APAGA\nSTART SALVA",draft,'A'+key);lab_display_text(screen,lab_rgb565(0xffffff),lab_rgb565(0x111827));}
void lab_storage_keyboard_button(int button,nvs_handle_t h){size_t n=strlen(draft);if(button==0)key=(key+25)%26;else if(button==3)key=(key+1)%26;else if(button==2)key=(key+21)%26;else if(button==1)key=(key+5)%26;else if(button==4&&n<LAB_TEXT_MAX){draft[n]='A'+key;draft[n+1]=0;}else if(button==5&&n)draft[n-1]=0;else if(button==7){esp_err_t e=lab_storage_save_console(h,draft);lab_display_text(e==ESP_OK?"SALVO":"ERRO AO SALVAR",lab_rgb565(e==ESP_OK?0x22c55e:0xf43f5e),lab_rgb565(0x111827));return;}lab_storage_keyboard_draw();}
