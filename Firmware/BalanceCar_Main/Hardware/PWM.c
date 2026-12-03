#include "stm32f10x.h"                  // Device header


void PWM_Init(void)
{
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);	//启用RCC时钟
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);	// 对APB2总线启用RCC时钟
	
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;		// 设置为复用推挽输出，将引脚的控制权从输出数据寄存器上断开，交给片上外设
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1;			
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	TIM_InternalClockConfig(TIM2);		// 选择使用内部时钟来驱动TIM2
	
	TIM_TimeBaseInitTypeDef TimeBaseInitStructure;
	TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;		// 在滤波时选择分频的模式
	TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;	// 设置为向上计数模式
	TimeBaseInitStructure.TIM_Period = 100 - 1;						// ARR设置自动重装器的值
	TimeBaseInitStructure.TIM_Prescaler = 36 - 1;						// PSC预分频器的值--这个和下面的参数决定了定时时间，可以通过公式计算得到(ARR)
	TimeBaseInitStructure.TIM_RepetitionCounter = 0;				// 设置重复计数器的值 (高级计数器才有)(PSC)
	TIM_TimeBaseInit(TIM2,&TimeBaseInitStructure);					// 初始化时基单元
	
	TIM_OCInitTypeDef TIM_OCInitStructure;
	TIM_OCStructInit(&TIM_OCInitStructure); 					// 为结构体赋初始值的函数，避免在使用高级定时器时，有些结构体参数没有进行配置而出现意外情况
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;			// 配置为PWM模式1
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
	TIM_OCInitStructure.TIM_Pulse = 0;							// CCR
	TIM_OC1Init(TIM2, &TIM_OCInitStructure);					// 输出比较通道1初始化
	TIM_OC2Init(TIM2, &TIM_OCInitStructure);	
	
	TIM_Cmd(TIM2, ENABLE);											// 使能计数器
}

void PWM_SetCompare1(uint16_t compare)							// 用于分配通道1的CCR的值
{
	TIM_SetCompare1(TIM2, compare);
}

void PWM_SetCompare2(uint16_t compare)							// 用于分配通道2的CCR的值
{
	TIM_SetCompare2(TIM2, compare);
}

