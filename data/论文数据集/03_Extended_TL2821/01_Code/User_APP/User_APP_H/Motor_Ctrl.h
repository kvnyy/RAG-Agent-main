//********************************************************************************************** 
// File name: Motor.h
// Author   : 陈家升
// Others   :
//********************************************************************************************** 
#ifndef _14_Motor_h_
#define _14_Motor_h_
//********************************************************************************************** 
#define		SleepSpeed							300									//	
#define		Speed1									400									//		
#define		Speed2									500
#define		Speed3									600								//
#define		Speed4									700								//20221110

//**********************************************************************************************
#define		CLK_Time_HZ							8000							//CLK信号的基准频率

//**********************************************************************************************
#define		RPM_Valve								15					//马达转速需要调整的临界值

#define		Valve_Level1						1
#define		Valve_Level2						2
#define		Valve_Level3						4
#define		Valve_Level4						8
#define		Valve_Level5						12


//********************************************************************************************** 
extern xdata unsigned int	FG1_COUNT;								//马达1的转速脉冲
extern xdata unsigned int	RPM1;											//马达1的转速
extern xdata unsigned int	RPM_Set;									//马达转速设定
extern xdata unsigned char FANMode;				
extern xdata unsigned int  Air_Volume;								//当前风挡的风量  立方米/时
extern xdata unsigned int  Second_Prob;
extern xdata unsigned char WorkMode;

//********************************************************************************************** 
extern bit F_MotorON;
extern bit F_MotoerERR;															//马达异常旗标	
extern bit Direction;																//马达方向
extern bit F_Nature;
extern bit F_Direction_NOW;
extern bit F_PM25_LOW;	//如果有经济自动模式，PM2.5连续1分钟低于24则启动此模式;当它为1时，PM2.5高于35退出此模式


//********************************************************************************************** 
void MotorInitial();
void DC_Motor1_Start();
void Motor1RPM_Cal();
void MotorPowerON_MAINLOOP();
void MotorSpeedSet();
void Nature_Windy();
void CLK_PWM_HZ();
void Motor_FG();
void CloseMashine();

//********************************************************************************************** 
#endif