#include "controls.h"
const int hol_button_gpio[HOL_BUTTON_COUNT]={4,6,7,21,14,15,16,17,18,8};
const char *hol_button_names[HOL_COLOR_COUNT]={"LEFT","DOWN","UP","RIGHT","A","B","SELECT","START","Y","X","A+B","SELECT+UP","SELECT+DOWN"};
int hol_pick_button(uint16_t pressed,hol_mode_t mode){
 if(mode==HOL_COMBOS){
  if((pressed&(1u<<6)) && (pressed&(1u<<2)))return 11;
  if((pressed&(1u<<6)) && (pressed&(1u<<1)))return 12;
  if((pressed&(1u<<4)) && (pressed&(1u<<5)))return 10;
 }
 if(mode==HOL_RANDOM || mode==HOL_BUTTON_COLORS || mode==HOL_COMBOS)
  for(int i=0;i<HOL_BUTTON_COUNT;i++)if(pressed&(1u<<i))return i;
 return -1;
}
uint32_t hol_random_color(uint32_t random){
 static const uint32_t palette[]={0xff0000,0x00ff00,0x0000ff,0xffff00,0xff00ff,0x00ffff,0xff8000,0x8000ff};
 return palette[random%8];
}
