#include "stm32f10x.h"                  // Device header
#include "delay.h"
#include "OLED.h"
#include "Timer.h"
#include "Key.h"
#include "AD.h"
#include "NRF24L01.h"

/* NRF24L01测试 */
uint8_t KeyNum, SendFlag, Key, SendStateFlag, SuccessRatio;

uint16_t AD_LH, AD_LV, AD_RH, AD_RV;		// 	用于存储摇杆的AD值(0-4095)

int8_t LH, LV, RH, RV;					//  用于存储处理完成的摇杆值(-100-100)

uint8_t CalculateSuccessRatio(uint8_t SendStateFlag);

uint8_t Mode;			// 小车的工作模式

int8_t DataProcess(uint16_t ADValue)
{
	int16_t Value;
	
	Value = ADValue - 2048;		// -2048—2047
	
	if (Value > 100)
	{
		Value -= 100;
	}
	else if(Value < -100)
	{
		Value += 100;
	}
	else
	{
		Value = 0;			// 死区
	}
	// Value -> -1948—1947
	
	return Value / 1949.0 * 101;
}


int main(void)
{
	OLED_Init();
	Key_Init();
	Timer_Init();
	NRF24L01_Init();
	AD_Init();
	
	

	while(1)
	{
		KeyNum = Key_GetNum();
		if (KeyNum)
		{
			Key = KeyNum;
		}
		if (KeyNum == 9)
		{
			Mode = !Mode;
			OLED_Clear();
		}
		
		AD_LH = AD_GetValue(ADC_Channel_0);
		AD_LV = AD_GetValue(ADC_Channel_1);
		AD_RH = AD_GetValue(ADC_Channel_2);
		AD_RV = AD_GetValue(ADC_Channel_3);
		
		//LH = (AD_LH + 1) / 4097.0 * 202 -101;			// 当我们将0-4095的值映射至-100至100时，由于ADC的值有抖动，所以会出现左右都无法到达满量程，所以我们将0-4096的值映射到-101到101，这样不到满量程的话就是左-100右100
		
		//LH = (AD_LH - 2048) / 2049.0 * 101;
		
		LH = DataProcess(AD_LH);
		LV = DataProcess(AD_LV);
		RH = DataProcess(AD_RH);
		RV = DataProcess(AD_RV);
		
		if (SendFlag == 1)
		{
			NRF24L01_TxPacket[0] = Mode;			// 人为定义的ID
			NRF24L01_TxPacket[1] = LH;
			NRF24L01_TxPacket[2] = LV;
			NRF24L01_TxPacket[3] = RH;
			NRF24L01_TxPacket[4] = RV;
			NRF24L01_TxPacket[5] = Key;
			
			SendStateFlag = NRF24L01_Send();		
			
			SuccessRatio = CalculateSuccessRatio(SendStateFlag);
			
			if (SendStateFlag == 1)			// 如果数据发送成功了，再把Key置零
			{
				Key = 0;
			}
			
			
			SendFlag = 0;
		}
		OLED_Printf(0, 0, OLED_8X16, "Sig:%02d", SuccessRatio);
		
		if (Mode == 0)
		{
			OLED_Printf(0, 16, OLED_8X16, "LH:%+04d", LH);
			OLED_Printf(0, 32, OLED_8X16, "LV:%+04d", LV);
			OLED_Printf(64, 16, OLED_8X16, "RH:%+04d", RH);
			OLED_Printf(64, 32, OLED_8X16, "RV:%+04d", RV);	
		}
		else		// 接收回传数据并显示
		{
			if (NRF24L01_Receive() == 1)
			{
				uint8_t ID = NRF24L01_RxPacket[0];
				if (ID == 0x02)
				{
					uint8_t LeftPWM = NRF24L01_RxPacket[1];
					uint8_t RightPWM = NRF24L01_RxPacket[2];
					float Angle = *(float *) &NRF24L01_RxPacket[4];			// 首先*取出地址，然后用float *指向该地址，最后用*引用该地址数据，赋值给Angle
					float LeftSpeed = *(float *) &NRF24L01_RxPacket[8];
					float RightSpeed = *(float *) &NRF24L01_RxPacket[12];
					
					OLED_Printf(0, 16, OLED_8X16, "Angle:%+06.1f", Angle);
					OLED_Printf(0, 32, OLED_8X16, "PWM:%+05d %+05d", LeftPWM, RightPWM);
					OLED_Printf(0, 48, OLED_8X16, "Spd:%+05.1f %+05.1f", LeftSpeed, RightSpeed);
					
				}
			}
		}
			
		OLED_Update();	
		
		
	}
}

uint8_t CalculateSuccessRatio(uint8_t SendStateFlag)
{
	static uint8_t SendStateFlagArray[10];
	static uint8_t p;
	
	uint8_t i, SuccessCount;
	
	SendStateFlagArray[p] = SendStateFlag;
	p ++;
	if (p >= 10 ){p = 0;}
	
	SuccessCount = 0;
	for (i=0; i<=10; i++)
	{
		if (SendStateFlagArray[i] == 1)
		{
			SuccessCount ++;
		}
	}
	
	return SuccessCount;
}


void TIM1_UP_IRQHandler(void)		// TIM1的定时中断函数
{
	static uint16_t Count;
	if (TIM_GetITStatus(TIM1, TIM_IT_Update) == SET)
	{
		Key_Tick();
		
		Count++;
		if (Count >= 100)		// 每100ms发送一次数据
		{
			Count = 0;
			SendFlag = 1;
		}

		TIM_ClearITPendingBit(TIM1, TIM_IT_Update);
	}
}
