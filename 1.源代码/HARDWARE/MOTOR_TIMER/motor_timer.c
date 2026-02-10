#include "motor_timer.h"

/*
TIM2_Init(999,7199);			//定时器初始化函数
*/

/**********************************
变量定义
**********************************/
_Bool flag_step2_o = 0;										//2号步进电机打开标志位
_Bool flag_step2_c = 0;										//2号步进电机关闭标志位
_Bool flag_Step2 = 0;											//2号步进电机状态标志位


/****
*******步进电机控制引脚初始化函数
*****/
static void Step_GPIO_Init(void)
{
	GPIO_InitTypeDef  GPIO_InitStructure;

	RCC_APB2PeriphClockCmd(STEP2_GPIO_CLK,ENABLE);				//使能端口时钟

	GPIO_InitStructure.GPIO_Pin  = STEP2_GPIO_PIN_A|STEP2_GPIO_PIN_B|STEP2_GPIO_PIN_C|STEP2_GPIO_PIN_D;		//引脚配置
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; 				//设置成推挽输出
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;		 		//IO口速度为50MHz
 	GPIO_Init(STEP2_GPIO_PORT, &GPIO_InitStructure);				//根据设定参数初始化
	GPIO_ResetBits(STEP2_GPIO_PORT,STEP2_GPIO_PIN_A|STEP2_GPIO_PIN_B|STEP2_GPIO_PIN_C|STEP2_GPIO_PIN_D);	//输出低电平

}

/****
*******定时器初始化函数：
*****/
static void TIM1_Init(void)
{
  TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
	NVIC_InitTypeDef NVIC_InitStructure;

	STEP_TIM_APBxClock_FUN(STEP_TIM_CLK, ENABLE); 								//时钟使能
	
	//定时器初始化
	TIM_TimeBaseStructure.TIM_Period = 100; 											//设置在下一个更新事件装入活动的自动重装载寄存器周期的值	
	TIM_TimeBaseStructure.TIM_Prescaler = 720-1; 									//设置用来作为TIMx时钟频率除数的预分频值
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1; 			//设置时钟分割:TDTS = Tck_tim
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;  	//TIM向上计数模式
	TIM_TimeBaseInit(STEP_TIM, &TIM_TimeBaseStructure); 					//根据指定的参数初始化TIMx的时间基数单位

	TIM_ITConfig(STEP_TIM,TIM_IT_Update,ENABLE ); 								//使能指定的定时器中断,允许更新中断

	//中断优先级NVIC设置
	NVIC_InitStructure.NVIC_IRQChannel = STEP_TIM_IRQ;  					//定时器中断
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;  		//先占优先级0级
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;  					//从优先级1级
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE; 							//IRQ通道被使能
	NVIC_Init(&NVIC_InitStructure);  															//初始化NVIC寄存器

	TIM_Cmd(STEP_TIM, ENABLE);  																	//使能定时器					 
}

/*********************************************************
 $ @description: 步进电机单步
 $ @param {step_number:步进电机号，step：第几步}
 $ @return {*}
 $ @author: hjx
**********************************************************/
static void STEP_MOTOR_4A(u8 step_number,u8 step)
{
	if(step_number == 1)
	{
		STEP2_A = 0,STEP2_B = 0,STEP2_C = 0,STEP2_D = 0;
	}
	if(step_number == 2)
	{
		if(step == 0)
		{
			STEP2_A = 1,STEP2_B = 0,STEP2_C = 0,STEP2_D = 0;
		}
		else if(step == 1)
		{
			STEP2_A = 0,STEP2_B = 1,STEP2_C = 0,STEP2_D = 0;
		}
		else if(step == 2)
		{
			STEP2_A = 0,STEP2_B = 0,STEP2_C = 1,STEP2_D = 0;
		}
		else if(step == 3)
		{
			STEP2_A = 0,STEP2_B = 0,STEP2_C = 0,STEP2_D = 1;
		}
		else
		{
			STEP2_A = 0,STEP2_B = 0,STEP2_C = 0,STEP2_D = 0;
		}
	}
}

/****
*******定时器中断服务函数
*****/
void STEP_TIM_IRQHandler(void)
{
	static int flag_step2_i = 0;
	static int flag_step2_count = 0;
	static int flag_step2_num = 128;
	
	if(TIM_GetITStatus(STEP_TIM, TIM_IT_Update) != RESET)  						//检查定时器更新中断发生与否
	{
		TIM_ClearITPendingBit(STEP_TIM, TIM_IT_Update);  								//清除定时器更新中断标志

		if(flag_step2_o == 1)
		{
			flag_step2_count++;
			if(flag_step2_count > STEP_SPEED)
			{
				flag_step2_count = 0;
				STEP_MOTOR_4A(2,4);
				STEP_MOTOR_4A(2,flag_step2_i--);
				if(flag_step2_i < 0)
				{
					flag_step2_i = 3;
					flag_step2_num--;
					if(flag_step2_num <= 0)
					{
						flag_step2_o = 0;
						flag_Step2 = 1;
						STEP_MOTOR_4A(2,4);
					}
				}
			}
		}
		else if(flag_step2_c == 1)
		{
			flag_step2_count++;
			if(flag_step2_count > STEP_SPEED)
			{
				flag_step2_count = 0;
				STEP_MOTOR_4A(2,4);
				STEP_MOTOR_4A(2,flag_step2_i++);
				if(flag_step2_i > 3)
				{
					flag_step2_i = 0;
					flag_step2_num++;
					if(flag_step2_num >= 128)
					{
						flag_step2_c = 0;
						flag_Step2 = 0;
						STEP_MOTOR_4A(2,4);
					}
				}
			}
		}
		else
		{
			STEP_MOTOR_4A(2,4);
		}
	}
}

/****
*******步进电机初始化函数
*****/	
void Step_Motor_Init(void)
{
	TIM1_Init();
	Step_GPIO_Init();
}



