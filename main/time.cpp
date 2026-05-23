#include "time.h"
#include "led.h"

volatile bool f_1s=0;
volatile bool f_20ms_key = 0;
volatile bool f_100ms_state = 0;
volatile bool f_100ms_adc = 0;
volatile bool f_100ms_led=0;
volatile bool f_100ms_dht = 0;
volatile bool f_1s_blink8= 0;

hw_timer_t *timer0 = NULL;
void tim_proc(void);

//定时器初始化
//per：定时时间，单位us
void time0_init(u32 per)
{
  /* timerBegin：初始化定时器指针
    第一个参数：设置定时器0（一共有四个定时器0、1、2、3）
    第二个参数：80分频（设置APB时钟，ESP32主频80MHz），80则时间单位为1Mhz即1us，1000000us即1s。
    第三个参数：计数方式，true向上计数 false向下计数
 */
  timer0 = timerBegin(0, 80, true);
  /* timerAlarmWrite：配置报警计数器保护值（就是设置时间）
     第一个参数：指向已初始化定时器的指针
     第二个参数：定时时间，这里为500000us  意思为0.5s进入一次中断
     第三个参数：是否重载，false定时器中断触发一次  true：死循环
  */
  timerAlarmWrite(timer0, per, true);
  /* timerAttachInterrupt：绑定定时器
     第一个参数：指向已初始化定时器的指针
     第二个参数：中断服务器函数
     第三个参数：true边沿触发，false电平触发
  */
  timerAttachInterrupt(timer0, &time0_isr, true); 
  timerAlarmEnable(timer0);//启用定时器
  //timerDetachInterrupt(timer0);//关闭定时器
}
//定时器中断函数
void IRAM_ATTR time0_isr()
{
  tim_proc();
}

void tim_proc(void)	
{
	static u8 cnt_20ms = 0;
	static u8 cnt_100ms = 0;
	static u16 cnt_800ms = 0;
	static u16 cnt_1s = 0;
	
	if (++cnt_20ms >= 10)
	{
		cnt_20ms = 0;
		f_20ms_key = 1;
	}
	if (++cnt_100ms >= 50)
	{
		cnt_100ms = 0;
		f_100ms_state = 1;f_100ms_led=1;f_100ms_adc = 1;f_100ms_dht =1;
	}
	if(++cnt_800ms>=400)
	{
		cnt_800ms = 0;
	}
	if(++cnt_1s >= 500)
	{
		cnt_1s = 0;
		f_1s = 1;
	}
}

