//*********************************************************************************************************************************************	
// File   :  .h
// Author :  Chen Jia Sheng
//        :  Xiamen Chipsun
//*********************************************************************************************************************************************	
#ifndef _Motor_h_
#define _Motor_h_
//*********************************************************************************************************************************************
#if BLDC_EN	
//*********************************************************************************************************************************************	
#define		Motor1_PWM							PW4M
#define		Motor_PWM_IO						PWMN0_ENABLE
//周期
#define		Motor1_CycleH						PW4YH
#define		Motor1_CycleL						PW4YL
//占空比  
#define		Motor1_DutyH						PW40DH
#define		Motor1_DutyL						PW40DL
#define		DIS_Motor_PWM_ISR()			PWM4_DIS()			//禁止PWM中断		

//*********************************************************************************************************************************************	
#define		IO_FG1									P23
#define 	FG1MON()								SETB0(P2M,3);							//0输入  1输出		SETB0设置为0
#define 	FG1UR()									SETB1(P2UR,3);						//1上拉  0禁止		SETB1设置为1

#define		IO_VSP									P34
#define 	VSPMON()								SETB1(P3M,4);							//0输入  1输出
#define 	VSPUR()									SETB0(P3UR,4);						//1上拉  0禁止

#define		VSP_OFF									0

#define		IO_MotorVCC							P52
#define 	MotorVCCMON()						SETB1(P5M,2);							//0输入  1输出
#define 	MotorVCCKUR()						SETB0(P5UR,2);						//1上拉  0禁止
#define		Motor1_VCC_ON						1
#define		Motor1_VCC_OFF					0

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
void Initial_Motor();

#endif

#endif