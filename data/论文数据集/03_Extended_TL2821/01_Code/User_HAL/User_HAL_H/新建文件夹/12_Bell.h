//*********************************************************************************************************************************************	
// File   :  05_Bell.h
// Author :  Chen Jia Sheng
//        :  Xiamen Chipsun
//*********************************************************************************************************************************************	
#ifndef Bell_H_
#define Bell_H_
//*********************************************************************************************************************************************	
#if BELL_EN	
//*********************************************************************************************************************************************	
#define		IO_BEEP_Control					P07
#define 	BEEP_MON()							SETB1(P0M,7);							//0输入  1输出
#define 	BEEP_UR()								SETB0(P0UR,7);						//1上拉  0禁止
//*********************************************************************************************************************************************	
#define		BEEP_PWM								PW3M
#define		BEEP_PWM_IO							PWMN0_ENABLE

//周期
#define		BEEP_CycleH							PW3YH
#define		BEEP_CycleL							PW3YL
//占空比  
#define		BEEP_DutyH							PW30DH
#define		BEEP_DutyL							PW30DL

#define		DIS_BELL_PWM_ISR()			PWM3_DIS()			//禁止PWM中断		

//*********************************************************************************************************************************************	
//周期的计算
//本项目的晶振：11.0592M	/4K =2765
#if	Sys_OSC	== OSC_Xtal	 
#define		Cycle_4KH								0x0A		
#define		Cycle_4KL								0xCD	
#define		Duty50_4KH							0x05
#define		Duty50_4KL							0x66
//本项目的晶振：11.0592M	/3K6 =3068
#define		Cycle_3K6H							0x0B		
#define		Cycle_3K6L							0xFC
//占空比  50%
#define		Duty50_3K6H							0x05
#define		Duty50_3K6L							0xFE


//本项目的晶振：11.0592M	/3K35 =3068
#define		Cycle_3K35H							0x0C		
#define		Cycle_3K35L							0xE7
//占空比  50%
#define		Duty50_3K35H						0x06
#define		Duty50_3K35L						0x73

#elif Sys_OSC	== OSC_32M
//本项目的晶振：32M	/4K =8000
#define		Cycle_4KH								0x1F		
#define		Cycle_4KL								0x40	
//占空比  50%
#define		Duty50_4KH							0x0F
#define		Duty50_4KL							0xA0

//本项目的晶振：32M	/3K6 =8888
#define		Cycle_3K6H							0x22		
#define		Cycle_3K6L							0xB8
//占空比  50%
#define		Duty50_3K6H							0x11
#define		Duty50_3K6L							0x5C

//本项目的晶振：32M	/3K35 =9552
#define		Cycle_3K35H							0x25		
#define		Cycle_3K35L							0x50
//占空比  50%
#define		Duty50_3K35H						0x12
#define		Duty50_3K35L						0xA8
//本项目的晶振：32M	/3K =10666
#define		Cycle_3KH								0x29		
#define		Cycle_3KL								0xAA
//占空比  50%
#define		Duty50_3KH							0x14
#define		Duty50_3KL							0xD5

//本项目的晶振：32M	/2K7 =11851
#define		Cycle_2K7H							0x2E		
#define		Cycle_2K7L							0x4B
//占空比  50%
#define		Duty50_2K7H							0x17
#define		Duty50_2K7L							0x25

//本项目的晶振：32M	/2K5 =12800
#define		Cycle_2K5H							0x32		
#define		Cycle_2K5L							0x00
//占空比  50%
#define		Duty50_2K5H							0x19
#define		Duty50_2K5L							0x00

#endif

#define		BEEP_VCC_ON				0
#define		BEEP_VCC_OFF			1
//*********************************************************************************************************************************************	
#define		Beautiful_Long_Time			80
#define		Beautiful_Short_Time		80

//*********************************************************************************************************************************************	
#define		PWMN_ENABLE							0x80											//使能PWM
#define		PWM_CLOCK_32MDIV128			0x00											//PWM1 timer Clock source
#define		PWM_CLOCK_32MDIV64			0x10
#define		PWM_CLOCK_32MDIV32			0x20
#define		PWM_CLOCK_32MDIV16			0x30
#define		PWM_CLOCK_32MDIV8				0x40
#define		PWM_CLOCK_32MDIV4				0x50
#define		PWM_CLOCK_32MDIV2				0x60
#define		PWM_CLOCK_32MDIV1				0x70

#define		PWMN3_ENABLE						0x08											//PWMN3CH使能
#define		PWMN2_ENABLE						0x04											//PWMN2CH使能
#define		PWMN1_ENABLE						0x02											//PWMN1CH使能
#define		PWMN0_ENABLE						0x01											//PWMN0CH使能	
//*********************************************************************************************************************************************	
#define		PWM1_DIS()							IEN2 &= 0xfd							//禁止PWM中断	
#define		PWM2_DIS()							IEN2 &= 0xf7							//禁止PWM中断	
#define		PWM3_DIS()							IRCON &= 0xef							//禁止PWM中断	
#define		PWM4_DIS()							IRCON &= 0xdf							//禁止PWM中断	


//*********************************************************************************************************************************************	
extern xdata unsigned char  Beep_Count;						//美音计时
extern xdata unsigned char  Beep_Count1;					//美音计时

extern bit F_RiseTune;									//1-2-3升调美音
extern bit F_DownTune;									//3-2-1降调美音
extern bit F_Beautiful_1short;					//短美音
extern bit F_Beautiful_1long;						//长美音
extern bit F_MU;

//*********************************************************************************************************************************************	
void Initial_BELL( );
void Beautiful_Buzzer_Contro( );
void BuzCall(unsigned char BeepTime1,unsigned int BeepCallTimeTemp2,unsigned int BeepStopTimeTemp2);

#endif 

#endif /* 05_Bell_H_ */