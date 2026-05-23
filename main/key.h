#ifndef KEY_H
#define KEY_H

#include <Arduino.h>
#include "public.h"
/* 引脚定义 S1:45 S2:38 S3:36 S4:19*/
// 引脚定义（对应您的原理图）
#define PIN_S1   47   // 对应返回代码 1
#define PIN_S2   45   // 对应返回代码 2
#define PIN_S3   38   // 对应返回代码 3
#define PIN_S4   36   // 对应返回代码 4

// 返回的按键代码（与原代码保持一致的 1~4）
#define KEY_S1   1
#define KEY_S2   2
#define KEY_S3   3
#define KEY_S4   4

// 全局变量
extern uint8_t key_code;

// 函数声明
void key_init(void);
uint8_t GetKey(void);
void key_proc(void);

#endif
