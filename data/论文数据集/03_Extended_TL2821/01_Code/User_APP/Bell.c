//***************************************************************************************************************** 
#include ".\CTK_Library\Config.h"
//***************************************************************************************************************** 
#include "..\User_HAL/User_HAL_H\00_User_HAL.h"
#include "..\User_APP/User_APP_H\00_User_APP.h"
//***************************************************************************************************************** 
#define Beep_MAINLOOP_TIME_MS    (10)                        //周期ms 

//***************************************************************************************************************** 
//7612CM
#define bell_ON()									PWM0A_Set(4000,3000);	//PWM1_Set(1,4000,1500,PWM1_PORT)
#define bell_OFF()								PWM0A_Set(4000,0);		//PWM1_Set(1,4000,0,PWM1_PORT)
#define Bell_SET_1()							PWM0A_Set(3348,3584)	
#define Bell_SET_2()							PWM0A_Set(3600,3333)	
#define Bell_SET_3()							PWM0A_Set(4000,3000)

//***************************************************************************************************************** 
//7615CM
//#define bell_ON()									PWM3_Set(1,4000,1500)	//PWM1_Set(1,4000,1500,PWM1_PORT)
//#define bell_OFF()								PWM3_Set(1,4000,0)		//PWM1_Set(1,4000,0,PWM1_PORT)
//#define Bell_SET_1()							PWM3_Set(1,3348,1792)	
//#define Bell_SET_2()							PWM3_Set(1,3600,1666)	
//#define Bell_SET_3()							PWM3_Set(1,4000,1500)


//***************************************************************************************************************** 
xdata TimeDly_t s_Beep_TimeDly;                      //

//***************************************************************************************************************** 
xdata unsigned char	 BeepTime =0;						//蜂鸣器响的次数、模式
xdata unsigned int   BeepCallTime;					//蜂鸣器响时间、循环次数
xdata unsigned int   BeepStopTime;					//蜂鸣器停时间
//xdata unsigned int   Beep10msTime;					//非美音计时寄存器
//xdata unsigned char  BeepType;							//1 为 1-2-3升调美音；2 为  3-2-1降调美音；3 为   短美音	
//xdata unsigned char  BeepCycleONTime=0;			//循环内的鸣叫次数



xdata unsigned char  Beep_Count;						//美音计时


xdata unsigned int   Beep10msTime;					//非美音计时寄存器
xdata unsigned char  Beep_Timer_Setter;

bit F_RiseTune;									//1-2-3升调美音
bit F_DownTune;									//3-2-1降调美音
bit F_Beautiful_1short;					//短美音
bit F_Beautiful_1long;					//长美音
bit F_MU;
//bit F_Beautiful_3short;


//***************************************************************************************************************** 
//
//***************************************************************************************************************** 
void Beautiful_RiseTune( )	//[开机1-2-3美音]
{
	BuzCall(0,0,0);
	if(Beep_Count==1)
	{
		IO_BEEP_VCC = BEEP_VCC_ON;					//开主音	
		Bell_SET_1();
	}
//	else if(Beep_Count<=10)
//	{		
////PWM3初始化 PWM3 rate is Fhosc/1  f_pwm3 = (11.0592M/1)/3303 =3348Hz 
////***************************************************************************************************************** 

//	}
	else if(Beep_Count==11)
	{

//PWM3初始化 PWM3 rate is Fhosc/1  f_pwm3 = (11.0592M/1)/3303 =3348Hz 
//***************************************************************************************************************** 
			IO_BEEP_VCC = BEEP_VCC_OFF;				//关主音		
	

	}		
	else if(Beep_Count==21)
	{	
		IO_BEEP_VCC = BEEP_VCC_ON;					//开主音	
		Bell_SET_2();
	}		
//	else if(Beep_Count<=30)
//	{	
////PWM3初始化 PWM3 rate is Fhosc/1  f_pwm3 = (11.0592M/1)/3068 =3605Hz
////***************************************************************************************************************** 
////		IO_BEEP_VCC = BEEP_VCC_ON;					//开主音	
//			
//		
//	}
	else if(Beep_Count==31)
	{
//PWM3初始化 PWM3 rate is Fhosc/1  f_pwm3 = (11.0592M/1)/3068 =3605Hz
//***************************************************************************************************************** 
		IO_BEEP_VCC = BEEP_VCC_OFF;				//关主音		

	}	
	else if(Beep_Count==41)
	{	
		IO_BEEP_VCC = BEEP_VCC_ON;					//开主音	
		Bell_SET_3();	
	}			

	else if(Beep_Count==51)
	{

//PWM3初始化 PWM3 rate is Fhosc/1  f_pwm3 = (11.0592M/1)/2765 = 4KHz 
//***************************************************************************************************************** 
		IO_BEEP_VCC = BEEP_VCC_OFF;				//关主音		
			

	}								
	else if(Beep_Count>90)
	{											
		F_RiseTune=0;

		IO_BEEP_VCC = BEEP_VCC_OFF;		
		bell_OFF();
		

	}
}


//***************************************************************************************************************** 
//
//***************************************************************************************************************** 
void Beautiful_DownTune( )			//[关机3-2-1美音]
{
	BuzCall(0,0,0);

	if(Beep_Count==1)
	{
		IO_BEEP_VCC = BEEP_VCC_ON;					//开主音	
		Bell_SET_3();			
	}
	else if(Beep_Count==11)
	{

//PWM3初始化 PWM3 rate is Fhosc/1  f_pwm3 = (11.0592M/1)/2765 = 4KHz 
//***************************************************************************************************************** 
			IO_BEEP_VCC = BEEP_VCC_OFF;				//关主音		
	

	}	

	
	else if(Beep_Count==21)
	{
		IO_BEEP_VCC = BEEP_VCC_ON;					//开主音	
		Bell_SET_2();	


	}
	else if(Beep_Count==31)
	{

//PWM3初始化 PWM3 rate is Fhosc/1  f_pwm3 = (11.0592M/1)/3068 =3605Hz
//***************************************************************************************************************** 
			IO_BEEP_VCC = BEEP_VCC_OFF;				//关主音		
	

	}		
	
	else if(Beep_Count==41)
	{
		
		IO_BEEP_VCC = BEEP_VCC_ON;					//开主音	
		Bell_SET_1();		

	}	
	else if(Beep_Count==51)
	{

//PWM3初始化 PWM3 rate is Fhosc/1  f_pwm3 = (11.0592M/1)/3303 =3348Hz 
//***************************************************************************************************************** 
			IO_BEEP_VCC = BEEP_VCC_OFF;				//关主音		
	

	}			
	else if(Beep_Count > 90)
	{											
		F_DownTune =0;
		
		IO_BEEP_VCC = BEEP_VCC_OFF;		
		bell_OFF();


	}
}

//***************************************************************************************************************** 
//有美音效果
//***************************************************************************************************************** 
void Beautiful_Tone( )							//[长短单声美音]
{
	
	if(Beep_Count<=2)						//[主音建议>=30ms,否则蜂鸣器差异可能会音量低]
	{
		IO_BEEP_VCC = BEEP_VCC_ON;	
	}	
	else if(Beep_Count==3)
	{
		IO_BEEP_VCC = BEEP_VCC_OFF;
		Bell_SET_3();	
		
	}	

	if(Beep_Count>=Beep_Timer_Setter)
	{
		F_Beautiful_1long = 0;
		F_Beautiful_1short = 0;
		bell_OFF();
		IO_BEEP_VCC = BEEP_VCC_OFF;
	}	
}

////***************************************************************************************************************** 
////有美音效果
////***************************************************************************************************************** 
//void Beautiful_3_Tone( )							//[3短声美音]
//{
//	
//	if(Beep_Count<=2)						//[主音建议>=30ms,否则蜂鸣器差异可能会音量低]
//	{
//		IO_BEEP_VCC = BEEP_VCC_ON;	
//	}
//	else if(Beep_Count==3)						//[主音建议>=30ms,否则蜂鸣器差异可能会音量低]
//	{
//		IO_BEEP_VCC = BEEP_VCC_OFF;

//		PWM0_Set(1,4000,1500,PWM0_PORT);							//开PWM
//		
//	}
//	else 	if(Beep_Count==31)						//[主音建议>=30ms,否则蜂鸣器差异可能会音量低]
//	{
//		IO_BEEP_VCC = BEEP_VCC_ON;	
//		
//	}
//	else if(Beep_Count==33)						//[主音建议>=30ms,否则蜂鸣器差异可能会音量低]
//	{
//		IO_BEEP_VCC = BEEP_VCC_OFF;

//	}
//	else 	if(Beep_Count==61)						//[主音建议>=30ms,否则蜂鸣器差异可能会音量低]
//	{
//		IO_BEEP_VCC = BEEP_VCC_ON;	
//	}
//	else if(Beep_Count==63)
//	{
//		IO_BEEP_VCC = BEEP_VCC_OFF;
//	
//	}		

//	if(Beep_Count>=90)
//	{
//		F_Beautiful_3short = 0;

//		IO_BEEP_VCC = BEEP_VCC_OFF;
//		PWM0_Set(1,4000,0,PWM0_PORT);								//关PWM			

//	}

//	
//}

//***************************************************************************************************************** 
//Progress: Buzzer Control   10ms
//入口参数：次数 BeepTime  ON时间 BeepCallTime，OFF时间BeepStopTime  						 					 
//当BeepTime等于250认为不间断，当BeepTime=251，则为短鸣的循环次数为BeepCallTime，几次鸣叫后的等待时间为BeepStopTime 					 
//***************************************************************************************************************** 
void BuzControl(void)
{	
	Beep10msTime++;
	if(BeepTime !=0)
	{ 
		IO_BEEP_VCC = BEEP_VCC_ON;					//开主音	
		
		if(Beep10msTime <=	BeepCallTime)
		{
//			BEEP_PWM |= PWMN_ENABLE;		//开PWM   蜂鸣器对应的IO口
//			PWM2_Set(1,4000,1500);		
			bell_ON();		//PWM1_Set(1,4000,1500,PWM1_PORT);							//开PWM
		}
		else if(Beep10msTime <=	BeepCallTime+BeepStopTime)
		{
//			BEEP_PWM &= 0x7F;						//关PWM
//			PWM2_Set(1,4000,0);		
			bell_OFF();		//PWM1_Set(1,4000,0,PWM1_PORT);							//开PWM
		}
		else
		{
			Beep10msTime =0;
			if(BeepTime<251)
			{
				BeepTime--;
			}


		}
	}
	else
	{
//			BEEP_PWM &= 0x7F;						//关PWM
			IO_BEEP_VCC = BEEP_VCC_OFF;
//			PWM2_Set(1,4000,0);		//
		bell_OFF();		//PWM1_Set(1,4000,0,PWM1_PORT);							//开PWM
	}
		
} 

void Beautiful_Buzzer_Contro( )		//[美音功能蜂鸣器单长或短音控制任务]
{
	Beep_Count++;						//[1-2-3美音独立计时变量防止开机时快速连按其它键被清零]

//***************************************************************************************************************** 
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
//***************************************************************************************************************** 

	else if(F_DownTune)									//[关机3-2-1]				降调
	{
		Beautiful_DownTune( );						//[关机3-2-1美音]		
	}	
//***************************************************************************************************************** 
	
	else if(F_Beautiful_1short)
	{
		Beep_Timer_Setter = Beautiful_Short_Time;
		
		Beautiful_Tone( );						//[长短单声美音]		
	}
//***************************************************************************************************************** 
	
	else if(F_Beautiful_1long)
	{
		Beep_Timer_Setter = Beautiful_Long_Time;
		
		Beautiful_Tone( );						//[长短单声美音]		
	}
//	else if(F_Beautiful_3short)
//	{
//		
//		Beautiful_3_Tone( );						//[长短单声美音]		
//	}

	
	else
	{ //非美音鸣叫
		Beep_Count = 0;

		
		BuzControl();
		
	}
	
}

//***************************************************************************************************************** 
// Progress:  Beep 寄存器赋值
//***************************************************************************************************************** 
void BuzCall(unsigned char BeepTime1,unsigned int BeepCallTimeTemp2,unsigned int BeepStopTimeTemp2)
{
	Beep10msTime =0;
	BeepTime = BeepTime1;
	BeepCallTime = BeepCallTimeTemp2;
	BeepStopTime = BeepStopTimeTemp2;
	
}


//***************************************************************************************************************** 
// Progress:  Beep 寄存器赋值
//***************************************************************************************************************** 
void Beautiful_Buzzer_MAINLOOP(void)
{
	if(TimeDly_ms(&s_Beep_TimeDly,Beep_MAINLOOP_TIME_MS) == 1)
	{
		Beautiful_Buzzer_Contro();

	}		
	
}

