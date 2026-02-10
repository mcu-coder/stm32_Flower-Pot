#include "sys.h"
#include "stdio.h"
#include "string.h"
#include "stdlib.h"
#include "math.h"
#include "delay.h"
#include "gpio.h"
#include "key.h"
#include "oled.h"
#include "usart.h"
#include "ds18b20.h"
#include "adc.h"
#include "motor_timer.h"
#include "sgp30.h"



/**********************************
变量定义
**********************************/
uint8_t key_num = 0;									//按键扫描标志位
uint8_t flag_display = 0;							//显示界面标志位
uint32_t time_num = 0;								//10ms计时
char display_buf[48] = {0};						//显示缓存区
_Bool flag_mode = 0;									//模式标志位

short temp_value = 0;                 //温度值
u16 temp_max = 40;                    //温度最大值
u16 temp_min = 10;                    //温度最小值

u16 humi_value = 0;										//土壤湿度值
u16 humi_min = 30;										//土壤湿度小值

u16 light_value = 0;									//光照值
u16 light_max = 60;										//光照最大值
u16 light_min = 30;										//光照最小值

_Bool animal_value = 0;								//动物检测

uint16_t co2_value = 0;						  	//co2值
uint16_t co2_max = 800;						  	//co2最大值

extern _Bool flag_step2_o;						//步进电机打开标志位
extern _Bool flag_step2_c;						//步进电机关闭标志位
extern _Bool flag_Step2;							//步进电机状态标志位

extern uint8_t usart1_buf[256];				//串口1接收数组


/**********************************
函数声明
**********************************/
void Key_function(void);							//按键函数
void Monitor_function(void);					//监测函数
void Display_function(void);					//显示函数
void Manage_function(void);						//处理函数


/****
*******	主函数 
*****/
int main(void)
{
  NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2); //配置中断优先分组
	Delay_Init();	    	 								//延时初始化	  
	Gpio_Init();		  									//IO初始化
	Key_Init();		  										//按键初始化
	Oled_Init();		  									//OLED初始化
	 
	
	while(1)
	{
		Key_function();										//按键函数
		Monitor_function();								//监测函数
		Display_function();								//显示函数
		Manage_function();								//处理函数

		time_num++;												//计时变量+1
		Delay_ms(10);
		if(time_num %10 == 0)
			LED_SYS = ~LED_SYS;
		if(time_num >= 5000)
		{
			time_num = 0;
		}
	}
}

/****
*******按键函数
*****/
void Key_function(void)
{
	key_num = Chiclet_Keyboard_Scan(0);		//按键扫描
	if(key_num != 0)											//有按键按下
	{
		switch(key_num)
		{
			case 1:								            //按键1，切换设置界面
				flag_display++;
				if(flag_display >= 7)
					flag_display = 0;
				
				Oled_Clear_All();					      //清屏
			break;
  
			default:
			break;
		}
	}
}

/****
*******监测函数
*****/
void Monitor_function(void)
{
	if(flag_display == 0)									//测量界面
	{
		if(time_num % 10 == 0)							  //获取数据
		{
			temp_value = DS18B20_Get_Temp();										//获取温度值
			humi_value = 99-30*(Get_Adc_Average(0,3)*3.3/4096.0);	//获取土壤湿度
			if(humi_value<10)humi_value=0;
			light_value = 99-30*(Get_Adc_Average(1,3)*3.3/4096.0);	//获取光照值
			if(CHECK_H == 0)																		//动物检测
				animal_value = 1;
			else
				animal_value = 0;
			Sgp30_Get_Co2_Value(&co2_value);										//获取co2值
		}
		  
	}
}

/****
*******显示函数
*****/
void Display_function(void)
{
	switch(flag_display)									//根据不同的显示模式标志位，显示不同的界面
	{
		case 0:									      			//界面0：显示温度值、湿度值、光照值、遮阳棚状态、雨水检测、动物、CO2、模式
			Oled_ShowCHinese(1,0,"温度");
			sprintf(display_buf,":%d ",temp_value/10);
			Oled_ShowString(1,4,display_buf);

			Oled_ShowCHinese(1,4,"湿度");
			sprintf(display_buf,":%d%% ",humi_value);
			Oled_ShowString(1,12,display_buf);

			Oled_ShowCHinese(2,0,"光照");
			sprintf(display_buf,":%d ",light_value);
			Oled_ShowString(2,4,display_buf);
			
			 

			if(flag_Step2 == 0)
				Oled_ShowCHinese(4,0,"遮阳：关闭");
			else
				Oled_ShowCHinese(4,0,"遮阳：打开");
 
		break;
		
	 
		
		default:
		break;
	}
}

/****
*******处理函数
*****/
void Manage_function(void)
{
	if(flag_display == 0)                  	//测量界面
	{
		if(flag_mode == 0)										//自动模式
		{
			if(temp_value > temp_max*10)				//如果温度大于最大值，开风扇
			{
				RELAY_FS = 1;
				RELAY_JR = 0;
			}
			 
			else																//否则关闭
			{
				RELAY_FS = 0;
				RELAY_JR = 0;
			}
  
      
      if(animal_value == 1)											//有动物，开启驱赶，否则关闭
      {
        RELAY_QG = 1;
      }
      else
      {
        RELAY_QG = 0;
      }
		}
    else
    {
      LED = 1;
      BEEP = 0;
    }
	}
	else													         //设置界面，关闭继电器、声光报警
	{
		LED = 1;
		BEEP = 0;
		RELAY_JR = 0;
		RELAY_QG = 0;
	}
}

