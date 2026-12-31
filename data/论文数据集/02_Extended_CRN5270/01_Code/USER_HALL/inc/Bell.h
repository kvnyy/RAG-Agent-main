// ********************************************************************************
// File   :  05_Bell.h
// Author :  Chen Jia Sheng
//        :  Xiamen Chipsun
// ********************************************************************************
#ifndef Bell_H_
#define Bell_H_

//====================================================================================//
#define		BEEP_PWM								PW3M
#define		BEEP_PWM_IO							PWMN0_ENABLE
//周期
#define		BEEP_CycleH							PW3YH
#define		BEEP_CycleL							PW3YL
//占空比  
#define		BEEP_DutyH							PW30DH
#define		BEEP_DutyL							PW30DL

//********************************************************************************
#define		IO_BEEP_VCC							P40
#define 	BEEPMON()								SETB1(P4M,0);							//0输入  1输出
#define 	BEEPUR()								SETB0(P4UR,0);						//1上拉  0禁止

#define		BEEP_VCC_ON							0
#define		BEEP_VCC_OFF						1

//====================================================================================//
#define		Beautiful_Short_Time		80												//单美音的尾音时间：80*10ms=800ms	
// ********************************************************************************
//蜂鸣器响3声(每声响0.2S，停0.8S)后1长停2S;可以根据需要变更
#define 	BeepONTime							20						
#define 	BeepCycleTime						20+80						//每声的周期
#define 	BeepCycleON							3								//1循环内响的次数

//********************************************************************************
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

//====================================================================================//
//周期的计算

//本项目的晶振：32M	/4K =8000			频率4K赫兹
#define		Cycle_4KH								0x1F		
#define		Cycle_4KL								0x40	
//占空比  50%
#define		Duty50_4KH							0x0F
#define		Duty50_4KL							0xA0

//本项目的晶振：32M	/3K6 =8888		频率3.6K赫兹
#define		Cycle_3K6H							0x22		
#define		Cycle_3K6L							0xB8
//占空比  50%
#define		Duty50_3K6H							0x11
#define		Duty50_3K6L							0x5C


//本项目的晶振：32M	/3K35 =9552		频率3.35K赫兹
#define		Cycle_3K35H							0x25		
#define		Cycle_3K35L							0x50
//占空比  50%
#define		Duty50_3K35H						0x12
#define		Duty50_3K35L						0xA8
//本项目的晶振：32M	/3K =10666		频率3K赫兹
#define		Cycle_3KH								0x29		
#define		Cycle_3KL								0xAA
//占空比  50%
#define		Duty50_3KH							0x14
#define		Duty50_3KL							0xD5

//本项目的晶振：32M	/2K7 =11851		频率2.7K赫兹
#define		Cycle_2K7H							0x2E		
#define		Cycle_2K7L							0x4B
//占空比  50%
#define		Duty50_2K7H							0x17
#define		Duty50_2K7L							0x25

//本项目的晶振：32M	/2K5 =12800		频率2.5K赫兹
#define		Cycle_2K5H							0x32		
#define		Cycle_2K5L							0x00
//占空比  50%
#define		Duty50_2K5H							0x19
#define		Duty50_2K5L							0x00


//********************************************************************************
extern xdata unsigned char  Beep_Count;						//美音计时
extern xdata unsigned char  Beep_Count1;					//美音计时
extern xdata unsigned char  BeepType;							//1 为 1-2-3升调美音；2 为  3-2-1降调美音；3 为   短美音	

//********************************************************************************

extern bit F_MU;

//********************************************************************************
void BEEP_Inital( );
void Beautiful_Buzzer_Contro( );
void BuzCall(unsigned char BeepTime1,unsigned int BeepCallTimeTemp2,unsigned int BeepStopTimeTemp2);



#endif /* 05_Bell_H_ */