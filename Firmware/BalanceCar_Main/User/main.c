#include "stm32f10x.h"                  // Device header
#include "delay.h"
#include "OLED.h"
#include "LED.h"
#include "Timer.h"
#include "Key.h"
#include "MPU6050.h"
#include "Motor.h"
#include "Encoder.h"
#include "Serial.h"
#include "BlueSerial.h"
#include "PID.h"
#include "NRF24L01.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>

/* MPU6050测试 */
int16_t AX, AY, AZ, GX, GY, GZ;
int8_t InterruptError;
int16_t TimerCount;

float AngleAcc;			// 用于存储加速度计计算得到的俯仰角
float AngleGyro;		// 存储角速度积分得到的角度值
float Angle;			// 存储滤波后的稳定角度

uint8_t KeyNum, RunFlag;		// RunFlag为运行标志位，1表示PID程序运行，0表示停止

int16_t LeftPWM, RightPWM;		// 左轮PWM，右轮PWM
int16_t AvePWM, DifPWM;		// 平均PWM，差分PWM

float LeftSpeed, RightSpeed;	//	左轮速度，右轮速度
float AveSpeed, DifSpeed;		//  平均速度，差分速度

PID_t AnglePID = {
	.Kp = 2.5,
	.Ki = 0.1,
	.Kd = 3.0,
	
	.OutMax = 100,
	.OutMin = -100,
	
	.OutOffset = 4.5,
	
	.ErrorIntMax = 600,
	.ErrorIntMin = -600,
};

PID_t SpeedPID = {
	.Kp = 1.7,
	.Ki = 0.01,
	.Kd = 0,
	
	.OutMax = 10,				// 这里速度环输出的控制量为小车的俯仰角度，我们设置极限俯仰角为-20到20
	.OutMin = -10,
	
	.ErrorIntMax = 150,
	.ErrorIntMin = -150,};

PID_t TurnPID = {
	.Kp = 4.0,
	.Ki = 4.0,
	.Kd = 0,
	
	.OutMax = 50,
	.OutMin = -50,
	
	.ErrorIntMax = 20,
	.ErrorIntMin = -20,};

int main(void)
{
	OLED_Init();
	MPU6050_Init();
	BlueSerial_Init();
	LED_Init();
	Key_Init();
	Motor_Init();
	Encoder_Init();
	Serial_Init();
	Timer_Init();
	NRF24L01_Init();
	
	while(1)
	{
		if (RunFlag) {LED_ON();} else {LED_OFF();}
		KeyNum = Key_GetNum();
		if (KeyNum == 1)
		{
			if (RunFlag == 0)
			{
				PID_Init(&AnglePID);
				PID_Init(&SpeedPID);
				PID_Init(&TurnPID);
				RunFlag = 1; 
			}
			else
			{
				RunFlag = 0;
			}
		}
		
		OLED_Clear();			// 每次重绘，避免留尾巴的现象
		OLED_Printf(0, 0, OLED_6X8, "  Angle");
		OLED_Printf(0, 8, OLED_6X8, "P:%05.2f", AnglePID.Kp);
		OLED_Printf(0, 16, OLED_6X8, "I:%05.2f", AnglePID.Ki);
		OLED_Printf(0, 24, OLED_6X8, "D:%05.2f", AnglePID.Kd);
		OLED_Printf(0, 32, OLED_6X8, "T:%+05.1f", AnglePID.Target);
		OLED_Printf(0, 40, OLED_6X8, "A:%+05.1f", Angle);				// 之所以给Angle是因为即使RunFlag为0时，该值也可以进行刷新
		OLED_Printf(0, 48, OLED_6X8, "O:%+05.0f", AnglePID.Out);

		OLED_Printf(0, 56, OLED_6X8, "GY:%+05d", GY);
		OLED_Printf(56, 56, OLED_6X8, "Offset:%02.0f", AnglePID.OutOffset);
		
		OLED_Printf(50, 0, OLED_6X8, "Speed");
		OLED_Printf(50, 8, OLED_6X8, "%05.2f", SpeedPID.Kp);
		OLED_Printf(50, 16, OLED_6X8, "%05.2f", SpeedPID.Ki);
		OLED_Printf(50, 24, OLED_6X8, "%05.2f", SpeedPID.Kd);
		OLED_Printf(50, 32, OLED_6X8, "%+05.1f", SpeedPID.Target);
		OLED_Printf(50, 40, OLED_6X8, "%+05.1f", AveSpeed);				
		OLED_Printf(50, 48, OLED_6X8, "%+05.0f", SpeedPID.Out);
		
		OLED_Printf(88, 0, OLED_6X8, "Turn");
		OLED_Printf(88, 8, OLED_6X8, "%05.2f", TurnPID.Kp);
		OLED_Printf(88, 16, OLED_6X8, "%05.2f", TurnPID.Ki);
		OLED_Printf(88, 24, OLED_6X8, "%05.2f", TurnPID.Kd);
		OLED_Printf(88, 32, OLED_6X8, "%+05.1f", TurnPID.Target);
		OLED_Printf(88, 40, OLED_6X8, "%+05.1f", DifSpeed);				
		OLED_Printf(88, 48, OLED_6X8, "%+05.0f", TurnPID.Out);
		OLED_Update();
		
		if (NRF24L01_Receive() == 1)
		{
			uint8_t ID = NRF24L01_RxPacket[0];
			if (ID == 0x00 || ID == 0x01)
			{
				if (ID == 0x01)			// 进行数据回传
				{
					NRF24L01_TxPacket[0] = 0x02;
					NRF24L01_TxPacket[1] = (int8_t)LeftPWM;
					NRF24L01_TxPacket[2] = (int8_t)RightPWM;
					*(float *) &NRF24L01_TxPacket[4] = Angle;			// 其中&先取地址，float *指向该地址，最后*取内容，将angle赋值给其即可。 4 5 6 7
					*(float *) &NRF24L01_TxPacket[8] = LeftSpeed;		// 8 9 10 11
					*(float *) &NRF24L01_TxPacket[12] = RightSpeed;		// 12 13 14 15
					
					NRF24L01_Send();
				}
				
				
//				int8_t LH = NRF24L01_RxPacket[1];
				int8_t LV = NRF24L01_RxPacket[2];
				int8_t RH = NRF24L01_RxPacket[3];
//				int8_t RV = NRF24L01_RxPacket[4];
				
				uint8_t KEY = NRF24L01_RxPacket[5];
				
				if (KEY == 1)		// 如果遥控器的K1被按下，则执行平衡车程序启动/停止的功能
				{
					if (RunFlag == 0)
					{
						PID_Init(&AnglePID);
						PID_Init(&SpeedPID);
						PID_Init(&TurnPID);
						RunFlag = 1; 
					}
					else
					{
						RunFlag = 0;
					}
				}
				
				SpeedPID.Target = LV / 25.0;  		// 左侧摇杆，单位为转/s，我们将其进行缩放，控制电机转速在-4转/s到+4转/s
				TurnPID.Target = RH /25.0;		
			}
		
		}
		
		if (BlueSerial_RxFlag == 1)
		{
			
			//strtok strcmp atoi/atof
			
			char *Tag = strtok(BlueSerial_RxPacket, ",");
			if (strcmp(Tag, "key") == 0)
			{
				char *Name = strtok(NULL, ",");
				char *Action = strtok(NULL, ",");
				
			}
			else if (strcmp(Tag, "slider") == 0)		// 滑杆数据包
			{
				char *Name = strtok(NULL, ",");
				char *Value = strtok(NULL, ",");
				
				if (strcmp(Name, "AngleKp") == 0)
				{
					AnglePID.Kp = atof(Value);		// 将Value的值转换为浮点数后给到PID参数
				}
				else if (strcmp(Name, "AngleKi") == 0)
				{
					AnglePID.Ki = atof(Value);		// 将Value的值转换为浮点数后给到PID参数
				}
				else if (strcmp(Name, "AngleKd") == 0)
				{
					AnglePID.Kd = atof(Value);		// 将Value的值转换为浮点数后给到PID参数
				}
				else if (strcmp(Name, "SpeedKp") == 0)
				{
					SpeedPID.Kp = atof(Value);		// 将Value的值转换为浮点数后给到PID参数
				}
				else if (strcmp(Name, "SpeedKi") == 0)
				{
					SpeedPID.Ki = atof(Value);		// 将Value的值转换为浮点数后给到PID参数
				}
				else if (strcmp(Name, "SpeedKd") == 0)
				{
					SpeedPID.Kd = atof(Value);		// 将Value的值转换为浮点数后给到PID参数
				}
				else if (strcmp(Name, "TurnKp") == 0)
				{
					TurnPID.Kp = atof(Value);		// 将Value的值转换为浮点数后给到PID参数
				}
				else if (strcmp(Name, "TurnKi") == 0)
				{
					TurnPID.Ki = atof(Value);		// 将Value的值转换为浮点数后给到PID参数
				}
				else if (strcmp(Name, "TurnKd") == 0)
				{
					TurnPID.Kd = atof(Value);		// 将Value的值转换为浮点数后给到PID参数
				}
				else if (strcmp(Name, "OutOffset") == 0)
				{
					AnglePID.OutOffset = atof(Value);		// 将Value的值转换为浮点数后给到PID参数
				}
				
			}
			else if (strcmp(Tag, "joystick") == 0)
			{
				int8_t LH = atoi(strtok(NULL, ","));
				int8_t LV = atoi(strtok(NULL, ","));
				int8_t RH = atoi(strtok(NULL, ","));
				int8_t RV = atoi(strtok(NULL, ","));
				
				SpeedPID.Target = LV / 25.0;  		// 左侧摇杆，单位为转/s，我们将其进行缩放，控制电机转速在-4转/s到+4转/s
				TurnPID.Target = RH /25.0;						// 右侧摇杆
			}
			
			BlueSerial_RxFlag = 0;
		}		
		
		BlueSerial_Printf("[plot,%f,%f,%f]", AnglePID.ErrorInt, SpeedPID.ErrorInt, TurnPID.ErrorInt);
		
	}
}
void TIM1_UP_IRQHandler(void)		// TIM1的定时中断函数
{
	static uint16_t Count0, Count1;			// 用于进行分频，10ms进入一次PID控制
	if (TIM_GetITStatus(TIM1, TIM_IT_Update) == SET)
	{
		TIM_ClearITPendingBit(TIM1, TIM_IT_Update);
		
		Key_Tick();
		
		Count0 ++;
		if (Count0==10)
		{
			// 1.计算俯仰角 2.PID计算 3.将PID输出的控制量作用于电机
			
			Count0 = 0;
			
			// 1.计算俯仰角
			MPU6050_GetData( &AX, &AY, &AZ, &GX, &GY, &GZ);		
			
			GY -= 71; 		// 抑制零点漂移问题
			
			AngleAcc = -atan2(AX, AZ) / 3.14159 *180;	// atan返回的是弧度制其返回值限制在-90到90之间，我们选择atan2其返回值在-180到180之间，不会出现俯仰角超过90改变符号的情况		
			
			AngleAcc += 0.9;		// 由于姿态传感器安装的误差，当小车竖直状态下，测得的俯仰角不是零度，所以这里将这个误差进行抵消。
			
			AngleGyro = Angle + GY /32768.0 *2000 * 0.01;  // 初始角度+角度变化 其中GY/32768*2000是实际的角速度，因为我们选择的配置是满量程2000°/s
			
			float Alpha = 0.01;		// 因为周期变长（1ms->10ms），所以这里的调控系数需要增大10倍才能达到和原来差不多的水平
			
			if (Angle > 50 || Angle<-50)	// 如果俯仰角过大则停止PID程序
			{
				RunFlag =0;
			}
			
			Angle = Alpha * AngleAcc + (1 - Alpha) * AngleGyro;		

			
			// 2.PID计算 
			if (RunFlag)
			{
				AnglePID.Actual = Angle;		// 1.设置输入：实际输入的角度. 不设置目标值时，目标值默认为0
				PID_Update(&AnglePID);			// 2.计算PID
				AvePWM = -AnglePID.Out;			// 3.取出PID控制量		在这里给负号是因为我们观察小车运行时，其属于调节情况加重小车倾斜，与希望的运动方向相反，所以我们给个负号以负反馈调节
				
				LeftPWM = AvePWM + DifPWM / 2;		// 变量变换
				RightPWM = AvePWM - DifPWM / 2;
				
				if (LeftPWM>100) {LeftPWM = 100;} else if (LeftPWM<-100) {LeftPWM = -100;}			// 限幅
				if (RightPWM>100) {RightPWM = 100;} else if (RightPWM<-100) {RightPWM = -100;}
				
				Motor_SetPWM(1, LeftPWM);			// 电机输出
				Motor_SetPWM(2, RightPWM);
			}
			else		// 如果不进行PID控制，则停止小车电机运动，防止小车失控
			{
				Motor_SetPWM(1, 0);
				Motor_SetPWM(2, 0);
			}
		}
		
		Count1 ++;
		if (Count1>=50)
		{
			Count1 = 0;
			
			// 1.编码器读取速度
			LeftSpeed = Encoder_Get(1) / 44.0 / 0.05 / 9.27666; 	//	触发数/极数/周期/减速比
			RightSpeed = Encoder_Get(2) / 44.0 / 0.05 / 9.27666;
			
			AveSpeed = (LeftSpeed + RightSpeed) / 2;
			DifSpeed = LeftSpeed - RightSpeed;
			
			//	2.速度环PID计算、转向环PID计算
			if (RunFlag)
			{
				SpeedPID.Actual = AveSpeed;
				PID_Update(&SpeedPID);
				AnglePID.Target = SpeedPID.Out;
				
				TurnPID.Actual = DifSpeed;
				PID_Update(&TurnPID);
				DifPWM = TurnPID.Out;
			}
		}

		
		if (TIM_GetITStatus(TIM1, TIM_IT_Update) == SET)		// 中断重叠检查
		{
			InterruptError = 1;
			TIM_ClearITPendingBit(TIM1, TIM_IT_Update);
		}
		else
		{
			InterruptError = 0;
		}
		TimerCount = TIM_GetCounter(TIM1);						// 定时中断函数执行的时长，对比我们设定的定时器周期可大概得知
	}
}



