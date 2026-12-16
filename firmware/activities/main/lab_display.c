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
static uint16_t row[W];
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
void lab_display_fill(uint16_t color){for(int i=0;i<W;i++)row[i]=color;area(0,0,W,H);for(int y=0;y<H;y++)send(row,sizeof(row));}
// Compact 5x7 glyphs for the student message. Unsupported characters become spaces.
static const uint8_t glyphs[][5]={
 {0x7e,0x11,0x11,0x11,0x7e},{0x7f,0x49,0x49,0x49,0x36},{0x3e,0x41,0x41,0x41,0x22},{0x7f,0x41,0x41,0x22,0x1c},{0x7f,0x49,0x49,0x49,0x41},{0x7f,0x09,0x09,0x09,0x01},{0x3e,0x41,0x49,0x49,0x7a},{0x7f,0x08,0x08,0x08,0x7f},{0x41,0x41,0x7f,0x41,0x41},{0x20,0x40,0x41,0x3f,0x01},{0x7f,0x08,0x14,0x22,0x41},{0x7f,0x40,0x40,0x40,0x40},{0x7f,0x02,0x0c,0x02,0x7f},{0x7f,0x04,0x08,0x10,0x7f},{0x3e,0x41,0x41,0x41,0x3e},{0x7f,0x09,0x09,0x09,0x06},{0x3e,0x41,0x51,0x21,0x5e},{0x7f,0x09,0x19,0x29,0x46},{0x26,0x49,0x49,0x49,0x32},{0x01,0x01,0x7f,0x01,0x01},{0x3f,0x40,0x40,0x40,0x3f},{0x1f,0x20,0x40,0x20,0x1f},{0x7f,0x20,0x18,0x20,0x7f},{0x63,0x14,0x08,0x14,0x63},{0x07,0x08,0x70,0x08,0x07},{0x61,0x51,0x49,0x45,0x43}};
static void rect(int x,int y,int w,int h,uint16_t color){if(x<0||y<0||x+w>W||y+h>H)return;for(int i=0;i<w;i++)row[i]=color;area(x,y,w,h);for(int j=0;j<h;j++)send(row,w*2);}
void lab_display_text(const char *s,uint16_t fg,uint16_t bg){lab_display_fill(bg);int x=12,y=16;for(;*s;s++){if(*s=='\n'||x>W-24){x=12;y+=24;if(y>H-18)break;if(*s=='\n')continue;}char c=*s;if(c>='a'&&c<='z')c-=32;if(c<'A'||c>'Z'){x+=12;continue;}const uint8_t *g=glyphs[c-'A'];for(int i=0;i<5;i++)for(int b=0;b<7;b++)if(g[i]&(1<<b))rect(x+i*2,y+b*2,2,2,fg);x+=14;}}
void lab_display_grid(const uint8_t cells[32*24],int cursor){static const uint32_t pal[]={0x111827,0xf43f5e,0x22c55e,0x3b82f6,0xfacc15,0xffffff};for(int y=0;y<24;y++){for(int x=0;x<32;x++){uint8_t v=cells[y*32+x];uint16_t color=lab_rgb565(pal[v<6?v:0]);for(int k=0;k<10;k++)row[x*10+k]=color;}if(cursor/32==y){int x=cursor%32;for(int k=0;k<10;k++)row[x*10+k]=lab_rgb565(0xffffff);}area(0,y*10,W,10);for(int k=0;k<10;k++)send(row,sizeof(row));}}
void lab_display_gallery(int index){static const uint32_t pal[]={0x0f172a,0x1d4ed8,0xf97316,0x22c55e};for(int y=0;y<H;y++){for(int x=0;x<W;x++){uint32_t c=index%3==0?pal[((x/40)+(y/30))%4]:index%3==1?pal[(x*x+y*y)/5000%4]:pal[((x/20)^(y/20))%4];row[x]=lab_rgb565(c);}area(0,y,W,1);send(row,sizeof(row));}}

// Envia um quadro indexado em faixas de 8 linhas por DMA, so as faixas que mudaram.
void lab_display_present(const uint8_t *px,const uint32_t *palette_rgb,int colors){
 static DMA_ATTR uint16_t strip[W*STRIP];static uint32_t seen[H/STRIP];static bool first=true;
 uint16_t pal[256];for(int i=0;i<colors&&i<256;i++)pal[i]=lab_rgb565(palette_rgb[i]);
 for(int s=0;s<H/STRIP;s++){
  const uint8_t *src=px+s*STRIP*W;uint32_t h=2166136261u;
  for(int i=0;i<W*STRIP;i++)h=(h^src[i])*16777619u;
  if(!first&&h==seen[s])continue;
  seen[s]=h;
  for(int i=0;i<W*STRIP;i++)strip[i]=pal[src[i]];
  area(0,s*STRIP,W,STRIP);send(strip,sizeof(strip));
 }
 first=false;
}
