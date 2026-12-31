/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2020
File name	: drv_pwm0.c
Author	 	: 
Version	 	: V0.1
Created Date	：2021/02/03
Function 	: PWM2初始化
Description	: 预置2.7KHz频率.
***************************************************************************/

/*include---------------------------------------------------*/
#include "..\MCU_DRV\inc\drv_pwm0.h"
#include "MCU_Init.h"
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/
/*蜂鸣器电源控制*/
#define BZVCC_PB_PIN  (P_BZ_VCC_BIT) 

/*Private Variable------------------------------------------*/
static xdata uint16_t s_PWM0_HighLevel_Set = 0x0000;		//pwm0.高电平控制寄存器.设置值
static xdata uint16_t s_PWM0_LowLevel_Set = 0x0000;			//pwm0.低电平控制寄存器.设置值

/*Function declare------------------------------------------*/
void bz_vcc_io_init(void);
void PWM0_Init(void);
/*Function--------------------------------------------------*/
/*----------Start of program code----------*/

/**
*@ Description:蜂鸣器MCU初始化
* @param req - none
* @param ind - none
* @return none
*/
void BZ_mcu_Init(void)
{
	bz_vcc_io_init();
	PWM0_Init();
}

/**
*@ Description:蜂鸣器电源口初始化
* @param req - none
* @param ind - none
* @return none
*/
void bz_vcc_io_init(void)
{
	DATAB &= ~BZVCC_PB_PIN;	//PB.预赋值.0xff 
	TRISB &= ~BZVCC_PB_PIN;	//GPIO->out (0-out,1-in)	
}

//==============================================================================//
/*
*@Function	: PWM3_Init
*@Description	: PWM3初始化,包括对应的IO口初始化
*@param in	: none
*@param		: none
*@return	: none
*/
//==============================================================================//
//#pragma message "编译，void PWM1_Init(void)函数"
void PWM0_Init(void)
{
	/*------PWM0A.set------*/
//	BUS2_REG_SET(0x33,0x01);		//选择.PWM0A
//	TRISB &= ~0x10;  //设置为IO输出.PB4

	/*------PWM0B.set------*/
	BUS2_REG_SET(0x33,0x02);		//选择.PWM0B
	TRISB &= ~0x40;  //设置为IO输出.PB6

	/*------PWM0C.set------*/
//	BUS2_REG_SET(0x33,0x04);		//选择.PWM0C
//	TRISC &= ~0x04;  //设置为IO输出.PC2
	
	/*------PWM0D.set------*/
//	BUS2_REG_SET(0x59,0x01);		//选择.PWM0D
//	TRISC &= ~0x02;  //设置为IO输出.PC1	
	
	/*------PWM0E.set------*/
//	BUS2_REG_SET(0x59,0x02);		//选择.PWM0E
//	TRISC &= ~0x01;  //设置为IO输出.PC0
	
	PWM0_Set(PWM0_FREQ_SET,50);				//1K,0%
	REG_ADDR = 0;
}
//------------------------------------------------------------------------------//
/*
*@Function	: PWM0_Set
*@Description	: PWM0参数设置
*@param in	: pwm_fre,pwm_ratio
*@param		: [pwm_fre]:频率(Hz);[pwm_ratio]-占空比(%):(0-100)
*@param		: [pwm_fre,pwm_duty]-[4000-110]-[4K,100%];[pwm_fre,pwm_duty]-[2000-50]-[2K,50%]
*@return	: none
*/
//------------------------------------------------------------------------------//
void PWM0_Set(uint32_t pwm_fre,uint8_t pwm_ratio)
{
	uint16_t xdata pwm_h = 0x00;
	uint16_t xdata pwm_l = 0x00;
	uint32_t xdata pwm_h_l = ((SYS_CLK_FRE*1000000*1.0) / (pwm_fre*1.0));

	if (pwm_ratio > 100)
	{
		pwm_h = (uint16_t)pwm_h_l;
		pwm_l = 0;
	}
	else
	{
		pwm_h = (uint16_t)((pwm_h_l * pwm_ratio) / 100);	//(ratio)%
		pwm_l = pwm_h_l - (uint32_t)pwm_h;
	}
	
	PWM0_L_L = 0;
	PWM0_L_H = 0;
	PWM0_H_L = 0;
	PWM0_H_H = 0;
	s_PWM0_LowLevel_Set = pwm_l;   //保存.PWM.低电平.设置值
	s_PWM0_HighLevel_Set = pwm_h;  //pwm0.低电平控制寄存器.设置值 
}

//==============================================================================//
/*
*@Function	: PWM0_On
*@Description	: PWM0打开
*@param in	: none
*@param		: none
*@return	: none
*/
//==============================================================================//
void PWM0_On(void)
{
	PWM0_L_L = (uint8_t)(s_PWM0_LowLevel_Set);
	PWM0_L_H = (uint8_t)(s_PWM0_LowLevel_Set >> 8);
	PWM0_H_L = (uint8_t)(s_PWM0_HighLevel_Set);
	PWM0_H_H = (uint8_t)(s_PWM0_HighLevel_Set >> 8);	
}

//==============================================================================//
/*
*@Function	: PWM3_Off
*@Description	: PWM3关闭
*@param in	: none
*@param		: none
*@return	: none
*/
//==============================================================================//
void PWM0_Off(void)
{
	PWM0_L_L = 0;
	PWM0_L_H = 0;
	PWM0_H_L = 0;
	PWM0_H_H = 0;	
}
/*----------End of program code----------*/
