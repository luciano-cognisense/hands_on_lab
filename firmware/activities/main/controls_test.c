#include <assert.h>
#include "controls.h"
int main(void){
 assert(hol_button_gpio[0]==4 && hol_button_gpio[1]==6 && hol_button_gpio[2]==7 && hol_button_gpio[3]==21);
 assert(hol_button_gpio[4]==14 && hol_button_gpio[5]==15 && hol_button_gpio[6]==16 && hol_button_gpio[7]==17 && hol_button_gpio[8]==18 && hol_button_gpio[9]==8);
 assert(hol_pick_button((1<<6)|(1<<2),HOL_COMBOS)==11);
 assert(hol_pick_button((1<<6)|(1<<1),HOL_COMBOS)==12);
 assert(hol_pick_button((1<<4)|(1<<5),HOL_COMBOS)==10);
 assert(hol_pick_button((1<<6)|(1<<2),HOL_BUTTON_COLORS)==2);
 assert(hol_pick_button(0,HOL_RANDOM)==-1);
 return 0;
}
