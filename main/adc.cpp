#include "adc.h"

uint16_t adc_get(uint8_t adc_pin) 
{
    return analogRead(adc_pin);   /* 返回ADC值 */
}


