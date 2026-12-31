//※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※
//												【蜂鸣器-所有函数集中位置】
//※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※※
//如果美音可以被非美音抢断可以将Beep_Count省下,同时可以将旗标省下，需要另外整理，此文档为升调和降调的最后一次一定会完整响完。
//美音旗标有4个： F_RiseTune   F_DownTune   F_Beautiful_1short   F_Beautiful_1long
//正常音的使用方法与原软件模块的第一种一致
//美音应用时需要举旗标和清除Beep_Count，升调有效时需要清除降调旗标，反之亦然。
//*********************************************************************************************************************************************	
#include "User_HAL/User_HAL_H/00_User_HAL.h"
//*********************************************************************************************************************************************	
#if BELL_EN	
//*********************************************************************************************************************************************	
xdata unsigned char  Beep_Count;						//美音计时
xdata unsigned char  Beep_Count1;						//美音计时
xdata unsigned char	 BeepTime =0;						//蜂鸣器响的次数、模式
xdata unsigned int   BeepCallTime;					//蜂鸣器响时间、循环次数
xdata unsigned int   BeepStopTime;					//蜂鸣器停时间
xdata unsigned int   Beep10msTime;					//非美音计时寄存器
xdata unsigned char  Beep_Timer_Setter;

//*********************************************************************************************************************************************	
bit F_RiseTune;									//1-2-3升调美音
bit F_DownTune;									//3-2-1降调美音
bit F_Beautiful_1short;					//短美音
bit F_Beautiful_1long;					//长美音
bit F_MU;

//*********************************************************************************************************************************************	
void Initial_BELL()
{
//本项目的晶振：11.0592M	
//PWM3初始化 PWM3 rate is Fhosc/1  f_pwm3 = (11.0592M/1)/2765 = 4KHz 
//*********************************************************************************************************************************************	
	BEEP_CycleH = Cycle_2K5H;						//定周期
	BEEP_CycleL = Cycle_2K5L;	
	BEEP_DutyH = Duty50_2K5H;						//占空比50%
	BEEP_DutyL = Duty50_2K5L;		

	BEEP_PWM = PWM_CLOCK_32MDIV1|BEEP_PWM_IO;		//初始化不使能，要用再开,不分频

	DIS_BELL_PWM_ISR();
//*********************************************************************************************************************************************		
//	BEEPMON();													//VCC控制IO口初始化   复用
//	BEEPUR();
	
}

//*********************************************************************************************************************************************	
//
//*********************************************************************************************************************************************	
void Beautiful_RiseTune( )	//[开机1-2-3美音]
{
	
	BEEP_PWM |= PWMN_ENABLE;		//开PWM   蜂鸣器对应的IO口
	
	if(Beep_Count<=10)
	{		
//PWM3初始化 PWM3 rate is Fhosc/1  f_pwm3 = (11.0592M/1)/3303 =3348Hz 
//*********************************************************************************************************************************************	
			IO_BEEP_Control = BEEP_VCC_ON;					//开主音			
			BEEP_CycleH = Cycle_3K35H;						//定周期
			BEEP_CycleL = Cycle_3K35L;	
	
			BEEP_DutyH = Duty50_3K35H;					//占空比50%
			BEEP_DutyL = Duty50_3K35L;		

	}
	else if(Beep_Count<=20)
	{

//PWM3初始化 PWM3 rate is Fhosc/1  f_pwm3 = (11.0592M/1)/3303 =3348Hz 
//*********************************************************************************************************************************************	
			IO_BEEP_Control = BEEP_VCC_OFF;				//关主音		
	

	}		
	
	else if(Beep_Count<=30)
	{	
//PWM3初始化 PWM3 rate is Fhosc/1  f_pwm3 = (11.0592M/1)/3068 =3605Hz
//*********************************************************************************************************************************************	
			IO_BEEP_Control = BEEP_VCC_ON;					//开主音	
			BEEP_CycleH = Cycle_3K6H;	
			BEEP_CycleL = Cycle_3K6L;	
	
			BEEP_DutyH = Duty50_3K6H;																					//占空比50%
			BEEP_DutyL = Duty50_3K6L;		
		
	}
	else if(Beep_Count<=40)
	{

//PWM3初始化 PWM3 rate is Fhosc/1  f_pwm3 = (11.0592M/1)/3068 =3605Hz
//*********************************************************************************************************************************************	
			IO_BEEP_Control = BEEP_VCC_OFF;				//关主音		
	

	}		
	else if(Beep_Count<=50)
	{
//PWM3初始化 PWM3 rate is Fhosc/1  f_pwm3 = (11.0592M/1)/2765 = 4KHz 
//*********************************************************************************************************************************************	
			BEEP_CycleH = Cycle_4KH;	
			BEEP_CycleL = Cycle_4KL;	
	
			BEEP_DutyH = Duty50_4KH;																					//占空比50%
			BEEP_DutyL = Duty50_4KL;		

	}	
	else if(Beep_Count<=90)
	{

//PWM3初始化 PWM3 rate is Fhosc/1  f_pwm3 = (11.0592M/1)/2765 = 4KHz 
//*********************************************************************************************************************************************	
			IO_BEEP_Control = BEEP_VCC_OFF;				//关主音		
	

	}								
	else
	{											
		F_RiseTune=0;

		IO_BEEP_Control = BEEP_VCC_OFF;		
		BEEP_PWM &= 0x7F;						//关PWM
		
			BEEP_CycleH = Cycle_2K5H;						//定周期
			BEEP_CycleL = Cycle_2K5L;	
			BEEP_DutyH = Duty50_2K5H;					//占空比50%
			BEEP_DutyL = Duty50_2K5L;	
		
//			BEEP_CycleH = Cycle_3K35H;						//定周期
//			BEEP_CycleL = Cycle_3K35L;	
//			BEEP_DutyH = Duty50_3K35H;					//占空比50%
//			BEEP_DutyL = Duty50_3K35L;
		
//			BEEP_CycleH = Cycle_3KH;						//定周期
//			BEEP_CycleL = Cycle_3KL;	
//			BEEP_DutyH = Duty50_3KH;					//占空比50%
//			BEEP_DutyL = Duty50_3KL;	
		
//			BEEP_CycleH = Cycle_2K7H;						//定周期
//			BEEP_CycleL = Cycle_2K7L;	
//			BEEP_DutyH = Duty50_2K7H;					//占空比50%
//			BEEP_DutyL = Duty50_2K7L;			
	
	}
}

//*********************************************************************************************************************************************	

//*********************************************************************************************************************************************	

void Beautiful_DownTune( )			//[关机3-2-1美音]
{
	BEEP_PWM |= PWMN_ENABLE;							//开PWM

	if(Beep_Count<=10)
	{

//PWM3初始化 PWM3 rate is Fhosc/1  f_pwm3 = (11.0592M/1)/2765 = 4KHz 
//*********************************************************************************************************************************************	
			IO_BEEP_Control = BEEP_VCC_ON;				//开主音		
			BEEP_CycleH = Cycle_4KH;	
			BEEP_CycleL = Cycle_4KL;	
	
			BEEP_DutyH = Duty50_4KH;																					//占空比50%
			BEEP_DutyL = Duty50_4KL;	

	}
	else if(Beep_Count<=20)
	{

//PWM3初始化 PWM3 rate is Fhosc/1  f_pwm3 = (11.0592M/1)/2765 = 4KHz 
//*********************************************************************************************************************************************	
			IO_BEEP_Control = BEEP_VCC_OFF;				//关主音		
	

	}	

	
	else if(Beep_Count<=30)
	{

//PWM3初始化 PWM3 rate is Fhosc/1  f_pwm3 = (11.0592M/1)/3068 =3605Hz
//*********************************************************************************************************************************************	
			IO_BEEP_Control = BEEP_VCC_ON;				//开主音				
			BEEP_CycleH = Cycle_3K6H;	
			BEEP_CycleL = Cycle_3K6L;	
	
			BEEP_DutyH = Duty50_3K6H;																					//占空比50%
			BEEP_DutyL = Duty50_3K6L;		

	}
	else if(Beep_Count<=40)
	{

//PWM3初始化 PWM3 rate is Fhosc/1  f_pwm3 = (11.0592M/1)/3068 =3605Hz
//*********************************************************************************************************************************************	
			IO_BEEP_Control = BEEP_VCC_OFF;				//关主音		
	

	}		
	
	else if(Beep_Count<=50)
	{

//PWM3初始化 PWM3 rate is Fhosc/1  f_pwm3 = (11.0592M/1)/3303 =3348Hz 
//*********************************************************************************************************************************************	
			BEEP_CycleH = Cycle_3K35H;						//定周期
			BEEP_CycleL = Cycle_3K35L;	
	
			BEEP_DutyH = Duty50_3K35H;					//占空比50%
			BEEP_DutyL = Duty50_3K35L;		

	}	
	else if(Beep_Count<=90)
	{

//PWM3初始化 PWM3 rate is Fhosc/1  f_pwm3 = (11.0592M/1)/3303 =3348Hz 
//*********************************************************************************************************************************************	
			IO_BEEP_Control = BEEP_VCC_OFF;				//关主音		
	

	}			
	else
	{											
		F_DownTune =0;
		
		IO_BEEP_Control = BEEP_VCC_OFF;		
		BEEP_PWM &= 0x7F;						//关PWM

//PWM3初始化 PWM3 rate is Fhosc/1  f_pwm3 = (11.0592M/1)/2765 = 4KHz 
//*********************************************************************************************************************************************	
//			BEEP_CycleH = Cycle_4KH;	
//			BEEP_CycleL = Cycle_4KL;	
//			BEEP_DutyH = Duty50_4KH;																					//占空比50%
//			BEEP_DutyL = Duty50_4KL;	
		
			BEEP_CycleH = Cycle_2K5H;						//定周期
			BEEP_CycleL = Cycle_2K5L;	
			BEEP_DutyH = Duty50_2K5H;					//占空比50%
			BEEP_DutyL = Duty50_2K5L;	
		
//			BEEP_CycleH = Cycle_3KH;						//定周期
//			BEEP_CycleL = Cycle_3KL;	
//			BEEP_DutyH = Duty50_3KH;					//占空比50%
//			BEEP_DutyL = Duty50_3KL;	

//			BEEP_CycleH = Cycle_2K7H;						//定周期
//			BEEP_CycleL = Cycle_2K7L;	
//			BEEP_DutyH = Duty50_2K7H;					//占空比50%
//			BEEP_DutyL = Duty50_2K7L;	
		
	}
}
//*********************************************************************************************************************************************	
//有美音效果
//*********************************************************************************************************************************************	

void Beautiful_Tone( )							//[长短单声美音]
{
	
	if(Beep_Count1<=2)						//[主音建议>=30ms,否则蜂鸣器差异可能会音量低]
	{
		IO_BEEP_Control = BEEP_VCC_ON;	
	}
	
	else
	{
		IO_BEEP_Control = BEEP_VCC_OFF;

		BEEP_PWM |= PWMN_ENABLE;							//开PWM
	}	
	

	if(Beep_Count1>=Beep_Timer_Setter)
	{

		F_Beautiful_1long = 0;
		F_Beautiful_1short = 0;

		BEEP_PWM &= 0x7F;						//关PWM		
		

	}

	
}
//*********************************************************************************************************************************************	
//Progress: Buzzer Control   10ms
//入口参数：次数 BeepTime  ON时间 BeepCallTime，OFF时间BeepStopTime  						 					 
//当BeepTime等于250认为不间断，当BeepTime=251，则为短鸣的循环次数为BeepCallTime，几次鸣叫后的等待时间为BeepStopTime 					 
//*********************************************************************************************************************************************	
void BuzControl(void)
{
	
		Beep10msTime++;
	
		if(BeepTime !=0)
		{ 
			IO_BEEP_Control = BEEP_VCC_ON;					//开主音	
			
			if(Beep10msTime <=	BeepCallTime)
			{
				BEEP_PWM |= PWMN_ENABLE;		//开PWM   蜂鸣器对应的IO口
			}
			else if(Beep10msTime <=	BeepCallTime+BeepStopTime)
			{
				BEEP_PWM &= 0x7F;						//关PWM
			}
			else
			{
				Beep10msTime =0;
				BeepTime--;


			}
		}
		else
		{
				BEEP_PWM &= 0x7F;						//关PWM
		}
			
} 

//*********************************************************************************************************************************************	

void Beautiful_Buzzer_Contro( )		//[美音功能蜂鸣器单长或短音控制任务]
{
	Beep_Count++;						//[1-2-3美音独立计时变量防止开机时快速连按其它键被清零]
	Beep_Count1++;
//*********************************************************************************************************************************************	
//开机1-2-3优先，如果在1-2-3过程中按了SPEED等键，要等待1-2-3完成时再发SPEED键有效短音
	
//	F_MU = 1;
	
	if(F_MU)
	{ //静音模式
		F_RiseTune = 0;
		F_DownTune = 0;
		F_Beautiful_1short = 0;
		F_Beautiful_1long = 0;
		BuzCall(0,0,0);
		Beep_Count = 0;
	}
	else if(F_RiseTune)		//[else if有效时会被if抢,避免快速反复开关机混音]
	{
		Beautiful_RiseTune( );						//[开机1-2-3美音]			升调
	}
//*********************************************************************************************************************************************	

	else if(F_DownTune)									//[关机3-2-1]				降调
	{
		Beautiful_DownTune( );						//[关机3-2-1美音]		
	}	
//*********************************************************************************************************************************************	
	
	else if(F_Beautiful_1short)
	{
		Beep_Timer_Setter = Beautiful_Short_Time;
		
		Beautiful_Tone( );						//[长短单声美音]		
	}
//*********************************************************************************************************************************************	
	
	else if(F_Beautiful_1long)
	{
		Beep_Timer_Setter = Beautiful_Long_Time;
		
		Beautiful_Tone( );						//[长短单声美音]		
	}	
	else
	{ //非美音鸣叫
		Beep_Count = 0;
		Beep_Count1 = 0;
		
		BuzControl();
		
	}


}

//*********************************************************************************************************************************************	
// Progress:  Beep 寄存器赋值
//*********************************************************************************************************************************************	
void BuzCall(unsigned char BeepTime1,unsigned int BeepCallTimeTemp2,unsigned int BeepStopTimeTemp2)
{
	Beep10msTime =0;
	BeepTime = BeepTime1;
	BeepCallTime = BeepCallTimeTemp2;
	BeepStopTime = BeepStopTimeTemp2;
	
}

 
#endif


