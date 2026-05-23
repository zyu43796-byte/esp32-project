#ifndef __LED_H
#define __LED_H

#include "Arduino.h"
#include "public.h"

/* 引脚定义 */
#define LED_GPIN       7   /* 开发板上LED连接到GPIO45引脚 */
#define LED_YPIN       16   
#define LED_RPIN       18   

/* 宏函数定义 */
#define LED_G(x)        digitalWrite(LED_GPIN, x)
#define LED_Y(x)        digitalWrite(LED_YPIN, x)
#define LED_R(x)        digitalWrite(LED_RPIN, x)

//#define LED_TOGGLE()  digitalWrite(LED_PIN, !digitalRead(LED_PIN))

/* 函数声明 */
void led_init(void);      /* led引脚初始化函数 */

#endif
