#include "led.h"

void led_init(void) 
{
    pinMode(LED_GPIN, OUTPUT);     /* 设置led引脚为输出模式 */
    digitalWrite(LED_GPIN, HIGH);  /* 结合原理图设计,实物LED获得高电平会熄灭 */
    pinMode(LED_YPIN, OUTPUT);     /* 设置led引脚为输出模式 */
    digitalWrite(LED_YPIN, HIGH);  /* 结合原理图设计,实物LED获得高电平会熄灭 */
    pinMode(LED_RPIN, OUTPUT);     /* 设置led引脚为输出模式 */
    digitalWrite(LED_RPIN, HIGH);  /* 结合原理图设计,实物LED获得高电平会熄灭 */
}


