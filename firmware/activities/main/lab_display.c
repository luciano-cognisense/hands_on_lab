#include "lab_display.h"
#include <string.h>
#include "esp_attr.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#define W 320
#define H 240
#define STRIP 8
static spi_device_handle_t lcd;
static void dc(int level){gpio_set_level(47,level);}
static void send(const void *data,int len){spi_transaction_t t={.length=len*8,.tx_buffer=data};ESP_ERROR_CHECK(spi_device_polling_transmit(lcd,&t));}
static void cmd(uint8_t c){dc(0);send(&c,1);}
static void data(const void *p,int n){dc(1);send(p,n);}
static void reg(uint8_t c,const uint8_t *p,int n){cmd(c);if(n)data(p,n);}
static void area(int x,int y,int w,int h){uint8_t a[4]={(uint8_t)(x>>8),(uint8_t)x,(uint8_t)((x+w-1)>>8),(uint8_t)(x+w-1)};reg(0x2a,a,4);a[0]=y>>8;a[1]=y;a[2]=(y+h-1)>>8;a[3]=y+h-1;reg(0x2b,a,4);cmd(0x2c);dc(1);}
uint16_t lab_rgb565(uint32_t rgb){uint16_t v=(((rgb>>16)&0xf8)<<8)|(((rgb>>8)&0xfc)<<3)|((rgb&0xf8)>>3);return (v>>8)|(v<<8);}
esp_err_t lab_display_init(void){
 gpio_config_t g={.pin_bit_mask=(1ULL<<47)|(1ULL<<3)|(1ULL<<39),.mode=GPIO_MODE_OUTPUT};esp_err_t e=gpio_config(&g);if(e!=ESP_OK)return e;
 gpio_set_level(39,0);gpio_set_level(3,0);vTaskDelay(pdMS_TO_TICKS(30));gpio_set_level(3,1);vTaskDelay(pdMS_TO_TICKS(120));
 spi_bus_config_t bus={.mosi_io_num=12,.miso_io_num=-1,.sclk_io_num=48,.quadwp_io_num=-1,.quadhd_io_num=-1,.max_transfer_sz=W*2*STRIP};e=spi_bus_initialize(SPI2_HOST,&bus,SPI_DMA_CH_AUTO);if(e!=ESP_OK)return e;
 spi_device_interface_config_t dev={.clock_speed_hz=40000000,.mode=0,.spics_io_num=-1,.queue_size=1};e=spi_bus_add_device(SPI2_HOST,&dev,&lcd);if(e!=ESP_OK)return e;
 cmd(0x01);vTaskDelay(pdMS_TO_TICKS(150));const uint8_t pf=0x55, mad=0x28;reg(0x3a,&pf,1);reg(0x36,&mad,1);cmd(0x11);vTaskDelay(pdMS_TO_TICKS(120));cmd(0x29);gpio_set_level(39,1);return ESP_OK;
}
void lab_display_backlight(int on){gpio_set_level(39,on?1:0);}

// Envia um quadro indexado em faixas de 8 linhas por DMA, so as faixas que mudaram.
void lab_display_present(const uint8_t *px,const uint32_t *palette_rgb,int colors){
 static DMA_ATTR uint16_t strip[W*STRIP];static uint32_t seen[H/STRIP];static bool first=true;
 uint16_t pal[256];for(int i=0;i<colors&&i<256;i++)pal[i]=lab_rgb565(palette_rgb[i]);
 uint32_t seed=2166136261u;               // mudou a paleta, redesenha mesmo com os mesmos indices
 for(int i=0;i<colors&&i<256;i++)seed=(seed^pal[i])*16777619u;
 for(int s=0;s<H/STRIP;s++){
  const uint8_t *src=px+s*STRIP*W;uint32_t h=seed;
  for(int i=0;i<W*STRIP;i++)h=(h^src[i])*16777619u;
  if(!first&&h==seen[s])continue;
  seen[s]=h;
  for(int i=0;i<W*STRIP;i++)strip[i]=pal[src[i]];
  area(0,s*STRIP,W,STRIP);send(strip,sizeof(strip));
 }
 first=false;
}
