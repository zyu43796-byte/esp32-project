
#ifndef __DHT11_H
#define __DHT11_H

#include "Arduino.h"
#include "esp_system.h"

/* 引脚定义 */
#define DHT11_DQ_PIN      GPIO_NUM_0       

/* 宏函数定义 */
#define DHT11_DQ_OUT(x)   gpio_set_level(DHT11_DQ_PIN, x)       //digitalWrite(DHT11_DQ, x) 
#define DHT11_DQ_IN       gpio_get_level(DHT11_DQ_PIN)          //digitalRead(DHT11_DQ)

#define DHT11_MODE_IN     gpio_set_direction(DHT11_DQ_PIN, GPIO_MODE_INPUT)   //pinMode(DHT11_DQ, INPUT_PULLUP)
#define DHT11_MODE_OUT    gpio_set_direction(DHT11_DQ_PIN, GPIO_MODE_OUTPUT)  //pinMode(DHT11_DQ, OUTPUT)

/* 函数声明 */
uint8_t dht11_init(void);                               /* dht11初始化函数 */
uint8_t dht11_check(void);                              /* 检测是否存在DHT11 */
uint8_t dht11_read_data(uint8_t *temp, uint8_t *humi);  /* 读取温湿度 */

#endif
