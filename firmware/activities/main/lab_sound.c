#include "lab_sound.h"
#include <stdint.h>
#include "driver/i2s_std.h"
#include "esp_timer.h"
static i2s_chan_handle_t tx;
static int phase;
esp_err_t lab_sound_init(void){i2s_chan_config_t cfg=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0,I2S_ROLE_MASTER);esp_err_t e=i2s_new_channel(&cfg,&tx,NULL);if(e!=ESP_OK)return e;i2s_std_config_t std={.clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(22050),.slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO),.gpio_cfg={.mclk=I2S_GPIO_UNUSED,.bclk=41,.ws=42,.dout=40,.din=I2S_GPIO_UNUSED}};e=i2s_channel_init_std_mode(tx,&std);if(e!=ESP_OK)return e;return i2s_channel_enable(tx);}
void lab_sound_tone(int hz,int ms){if(!tx||hz<1||ms<1)return;int frames=ms*22050/1000;while(frames>0){int16_t pcm[256*2];int count=frames>256?256:frames;for(int i=0;i<count;i++){phase+=hz;if(phase>=22050)phase-=22050;int16_t sample=phase<11025?1800:-1800;pcm[2*i]=sample;pcm[2*i+1]=sample;}size_t written=0;i2s_channel_write(tx,pcm,count*4,&written,100);frames-=count;}}
void lab_sound_stop(void){if(!tx)return;int16_t silence[128*2]={0};size_t written=0;i2s_channel_write(tx,silence,sizeof(silence),&written,100);}
