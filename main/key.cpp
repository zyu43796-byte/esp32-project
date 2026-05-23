#include "key.h"

uint8_t key_code = 0;

void key_init(void) 
{
    // 设置为上拉输入，按下时为 LOW
    pinMode(PIN_S1, INPUT_PULLUP);
    pinMode(PIN_S2, INPUT_PULLUP);
    pinMode(PIN_S3, INPUT_PULLUP);
    pinMode(PIN_S4, INPUT_PULLUP);
}

uint8_t GetKey(void)
{
    uint8_t k_tmp = 0;
    
    if (digitalRead(PIN_S1) == LOW) {
        k_tmp = KEY_S1;
    }
    else if (digitalRead(PIN_S2) == LOW) {
        k_tmp = KEY_S2;
    }
    else if (digitalRead(PIN_S3) == LOW) {
        k_tmp = KEY_S3;
    }
    else if (digitalRead(PIN_S4) == LOW) {
        k_tmp = KEY_S4;
    }
    
    return k_tmp;
}

void key_proc(void)
{
    static uint8_t k_state = 0;
    static uint8_t _key = 0;
    uint8_t k_tmp;
    
    k_tmp = GetKey();
    
    switch (k_state)
    {
        case 0:  // 空闲
            if (k_tmp) {
                k_state = 1;
            }
            break;
        case 1:  // 按下确认（消抖）
            if (k_tmp) {
                _key = k_tmp;
                k_state = 2;
            } else {
                k_state = 0;
            }
            break;
        case 2:  // 等待释放
            if (!k_tmp) {
                key_code = _key;  // 按键释放时才更新 key_code
                k_state = 0;
            }
            break;
    }
}