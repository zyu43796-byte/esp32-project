#ifndef _time_H
#define _time_H

#include "public.h"

//变量声明
extern hw_timer_t *timer0;
extern volatile bool f_1s;
extern volatile bool f_20ms_key;
extern volatile bool f_100ms_state;
extern volatile bool f_100ms_adc;
extern volatile bool f_100ms_led;
extern volatile bool f_100ms_dht ;
extern volatile bool f_1s_blink8;

//函数声明
void time0_init(u32 per);
void time0_isr(void);

#endif
