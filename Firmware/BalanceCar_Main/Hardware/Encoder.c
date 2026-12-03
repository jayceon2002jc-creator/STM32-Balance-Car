#include "stm32f10x.h"                  // Device header

void Encoder_Init(void)
{
	/* TIM3初始化 */
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);	//启用RCC时钟
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);	// 对APB2总线启用RCC时钟
	
	
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;		// 设置为复用推挽输出，将引脚的控制权从输出数据寄存器上断开，交给片上外设
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;			
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	//TIM_InternalClockConfig(TIM3);		由于编码器接口会托管时钟，编码器接口就是一个带方向控制的外部时钟，所以内部时钟不需要了
	
	TIM_TimeBaseInitTypeDef TimeBaseInitStructure;
	TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;		// 在滤波时选择分频的模式
	TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;	// 这个参数没有作用，因为计数方向被编码器托管
	TimeBaseInitStructure.TIM_Period = 65536 - 1;						// ARR设置自动重装器的值(后面要把CNT给到CCR，为了避免溢出，我们给到最大)
	TimeBaseInitStructure.TIM_Prescaler = 1 - 1;						// 编码器计数时，我们选择不进行分频
	TimeBaseInitStructure.TIM_RepetitionCounter = 0;				// 设置重复计数器的值 (高级计数器才有)(PSC)
	TIM_TimeBaseInit(TIM3,&TimeBaseInitStructure);					// 初始化时基单元
	
	TIM_ICInitTypeDef TIM_ICInitStructure;
	TIM_ICStructInit(&TIM_ICInitStructure);					// 因为有些参数没有配置，所以我们使用结构体初始化函数给结构体赋初始值
	TIM_ICInitStructure.TIM_Channel = TIM_Channel_1;
	TIM_ICInitStructure.TIM_ICFilter = 0xF;
	//TIM_ICInitStructure.TIM_ICPolarity = TIM_ICPolarity_Rising;		// 高低电平极性不反转，由于编码器配置函数中会进行配置，所以这里不配置了
	//TIM_ICInitStructure.TIM_ICPrescaler = TIM_ICPSC_DIV1;				这两个参数用不到了
	//TIM_ICInitStructure.TIM_ICSelection = TIM_ICSelection_DirectTI;
	
	TIM_ICInit(TIM3, &TIM_ICInitStructure);							// 将参数配置写入硬件寄存器
	
	TIM_ICInitStructure.TIM_Channel = TIM_Channel_2;
	TIM_ICInitStructure.TIM_ICFilter = 0xF;

	
	TIM_ICInit(TIM3, &TIM_ICInitStructure);		

	TIM_EncoderInterfaceConfig(TIM3, TIM_EncoderMode_TI12, TIM_ICPolarity_Rising, TIM_ICPolarity_Rising);	// 配置编码器接口（注意该函数需要位于ICInit函数的下面，否则ICInit函数的参数配置就将其覆盖了）

	TIM_Cmd(TIM3, ENABLE);

	/* TIM4初始化 */
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);	//启用RCC时钟
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);	// 对APB2总线启用RCC时钟
	
	
	
//	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;		// 设置为复用推挽输出，将引脚的控制权从输出数据寄存器上断开，交给片上外设
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;			
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	
	//TIM_InternalClockConfig(TIM3);		由于编码器接口会托管时钟，编码器接口就是一个带方向控制的外部时钟，所以内部时钟不需要了
	
//	TIM_TimeBaseInitTypeDef TimeBaseInitStructure;
	TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;		// 在滤波时选择分频的模式
	TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;	// 这个参数没有作用，因为计数方向被编码器托管
	TimeBaseInitStructure.TIM_Period = 65536 - 1;						// ARR设置自动重装器的值(后面要把CNT给到CCR，为了避免溢出，我们给到最大)
	TimeBaseInitStructure.TIM_Prescaler = 1 - 1;						// 编码器计数时，我们选择不进行分频
	TimeBaseInitStructure.TIM_RepetitionCounter = 0;				// 设置重复计数器的值 (高级计数器才有)(PSC)
	TIM_TimeBaseInit(TIM4,&TimeBaseInitStructure);					// 初始化时基单元
	
//	TIM_ICInitTypeDef TIM_ICInitStructure;
	TIM_ICStructInit(&TIM_ICInitStructure);					// 因为有些参数没有配置，所以我们使用结构体初始化函数给结构体赋初始值
	TIM_ICInitStructure.TIM_Channel = TIM_Channel_1;
	TIM_ICInitStructure.TIM_ICFilter = 0xF;
	//TIM_ICInitStructure.TIM_ICPolarity = TIM_ICPolarity_Rising;		// 高低电平极性不反转，由于编码器配置函数中会进行配置，所以这里不配置了
	//TIM_ICInitStructure.TIM_ICPrescaler = TIM_ICPSC_DIV1;				这两个参数用不到了
	//TIM_ICInitStructure.TIM_ICSelection = TIM_ICSelection_DirectTI;
	
	TIM_ICInit(TIM4, &TIM_ICInitStructure);							// 将参数配置写入硬件寄存器
	
	TIM_ICInitStructure.TIM_Channel = TIM_Channel_2;
	TIM_ICInitStructure.TIM_ICFilter = 0xF;

	
	TIM_ICInit(TIM4, &TIM_ICInitStructure);		

	TIM_EncoderInterfaceConfig(TIM4, TIM_EncoderMode_TI12, TIM_ICPolarity_Rising, TIM_ICPolarity_Falling);	// 配置编码器接口（注意该函数需要位于ICInit函数的下面，否则ICInit函数的参数配置就将其覆盖了）
 
	TIM_Cmd(TIM4, ENABLE);
}

int16_t Encoder_Get(uint8_t n)
{
	int16_t Temp;
	if (n == 1)
	{
		Temp = TIM_GetCounter(TIM3);
		TIM_SetCounter(TIM3, 0);
		return Temp;		
	}
	else if (n == 2)
	{
		Temp = TIM_GetCounter(TIM4);
		TIM_SetCounter(TIM4, 0);
		return Temp;	
	}
	return 0;
}

