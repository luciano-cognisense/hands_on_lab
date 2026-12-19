#include "lab_sound.h"
#include <stdint.h>
#include "driver/i2s_std.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
static i2s_chan_handle_t tx;
static int phase;
esp_err_t lab_sound_init(void){i2s_chan_config_t cfg=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0,I2S_ROLE_MASTER);cfg.dma_desc_num=3;cfg.dma_frame_num=128;cfg.auto_clear=true; /* ~17 ms: a tecla responde rapido */esp_err_t e=i2s_new_channel(&cfg,&tx,NULL);if(e!=ESP_OK)return e;i2s_std_config_t std={.clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(22050),.slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO),.gpio_cfg={.mclk=I2S_GPIO_UNUSED,.bclk=41,.ws=42,.dout=40,.din=I2S_GPIO_UNUSED}};e=i2s_channel_init_std_mode(tx,&std);if(e!=ESP_OK)return e;return i2s_channel_enable(tx);}
void lab_sound_tone(int hz,int ms){if(!tx||hz<1||ms<1)return;int frames=ms*22050/1000;while(frames>0){int16_t pcm[256*2];int count=frames>256?256:frames;for(int i=0;i<count;i++){phase+=hz;if(phase>=22050)phase-=22050;int16_t sample=phase<11025?1800:-1800;pcm[2*i]=sample;pcm[2*i+1]=sample;}size_t written=0;i2s_channel_write(tx,pcm,count*4,&written,100);frames-=count;}}
void lab_sound_stop(void){if(!tx)return;int16_t silence[128*2]={0};size_t written=0;i2s_channel_write(tx,silence,sizeof(silence),&written,100);}

// Um bloco curto da onda quadrada (ou silencio), com rampa para nao estalar.
void lab_sound_stream(int hz){
 static int16_t pcm[128*2];static int level=0,last_hz=0;
 if(!tx)return;
 if(hz>0)last_hz=hz;
 for(int i=0;i<128;i++){
  if(hz>0){if(level<1800)level+=30;}else if(level>0)level-=30;
  phase=(phase+last_hz)%22050;
  int16_t v=(int16_t)(phase<11025?level:-level);
  pcm[2*i]=v;pcm[2*i+1]=v;
 }
 size_t written=0;i2s_channel_write(tx,pcm,sizeof(pcm),&written,portMAX_DELAY);
}
