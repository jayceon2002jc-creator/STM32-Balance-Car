#include "stm32f10x.h"                  // Device header

void AD_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
	
	RCC_ADCCLKConfig(RCC_PCLK2_Div6);		// 72M / 6 = 12M
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;		// 将GPIO端口设置为模拟输入模式
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_3;			// 对应ADC1
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	ADC_RegularChannelConfig(ADC1, ADC_Channel_0, 1, ADC_SampleTime_55Cycles5);		// 配置规则组通道，指定序列1为通道0
	
	
	ADC_InitTypeDef ADC_InitStructure;
	ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;						// 配置为单ADC模式
	ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;					// 数据对齐为右对齐
	ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;		// 外部触发源选择
	ADC_InitStructure.ADC_ScanConvMode = DISABLE;							// 配置为非扫描模式(对应使用单通道)
	ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;						// 配置转换模式为单次
	ADC_InitStructure.ADC_NbrOfChannel = 1;									// 配置扫描通道的数量
	ADC_Init(ADC1, &ADC_InitStructure);
	
	ADC_Cmd(ADC1, ENABLE);				// 开启ADC电源
	
	ADC_ResetCalibration(ADC1);				// 复位校准
	while (ADC_GetResetCalibrationStatus(ADC1) == SET);		// 等待复位校准完成 -> 如果该寄存器的值为1则一直空循环等待
	ADC_StartCalibration(ADC1);				// 开始校准
	while(ADC_GetCalibrationStatus(ADC1) == SET);			// 等待校准完成
	
}

uint16_t AD_GetValue(uint8_t ADC_Channel)
{
	ADC_RegularChannelConfig(ADC1, ADC_Channel, 1, ADC_SampleTime_55Cycles5);		// 配置规则组通道来实现多通道ADC模式
	ADC_SoftwareStartConvCmd(ADC1, ENABLE);							// 软件启动转换
	while(ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET);			// 等待转换完成标志位(转换完成时EOC会置1，故当EOC为0时空循环)
	return ADC_GetConversionValue(ADC1);							// 得到对应的ADC通道的寄存器数据（该函数会直接读取ADC的DR数据寄存器，在读取DR寄存器后EOC标志位会自动清零，所以后续我们不手动给标志位清零了）
}


