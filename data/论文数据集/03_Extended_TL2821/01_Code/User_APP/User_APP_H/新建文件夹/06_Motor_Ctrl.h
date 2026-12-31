//*********************************************************************************************************************************************	
// File   :  .h
// Author :  Chen Jia Sheng
//        :  Xiamen Chipsun
//*********************************************************************************************************************************************	
#ifndef _Motor_Ctrl_H_
#define _Motor_Ctrl_H_
//*********************************************************************************************************************************************	
#if BLDC_EN	

//*********************************************************************************************************************************************	
#define		SleepSpeed							300								//RPM
#define		SleepSpeed_LOW					SleepSpeed-50			//RPM   睡眠时禁止调速
#define		SleepSpeed_HI						SleepSpeed+50			//RPM   睡眠时禁止调速

#define		Speed1									600
#define		Speed2									900
#define		Speed3									1200
#define		Speed4									1550
//*********************************************************************************************************************************************	
#define		RPM_XiShu								5									//12个脉冲/转;换算成分钟*5	

//*********************************************************************************************************************************************	
#if	VSP_OFF == 0
	#define		Start_PWMH							0x00
	#define		Start_PWML							0x68

	#define		Test_PWMH								0x00
	#define		Test_PWML								0x90			//VSP = 2.92V   工装程序使用
	
#elif	VSP_OFF == 1
	#define		Start_PWMH							0x01
	#define		Start_PWML							0x70

	#define		Test_PWMH								0x01
	#define		Test_PWML								0x3C			//需要实际调试   工装程序使用
		
#endif	

//*********************************************************************************************************************************************	
#define		RPM_Valve								15					//马达转速需要调整的临界值

#define		Valve_Level1						1						//调整步距
#define		Valve_Level2						2
#define		Valve_Level3						4
#define		Valve_Level4						8
#define		Valve_Level5						15


//*********************************************************************************************************************************************	
extern xdata unsigned int	FG1_COUNT;								//马达1的转速脉冲
extern xdata unsigned int	RPM1;											//马达1的转速
extern xdata unsigned int	RPM_Set;									//马达转速设定
extern xdata unsigned char FANMode;									//风速档
extern xdata unsigned char WorkMode;
extern xdata unsigned char TEST_TL;

//*********************************************************************************************************************************************	
extern bit F_MotorON;
extern bit F_MotoerERR;															//马达异常旗标	



//*********************************************************************************************************************************************	
void MotorInitial();
void DC_Motor1_Start();
void Motor1RPM_Cal();
void MotorPowerON();
void MotorSpeedSet();
void Motor_FG();

#endif

#endif