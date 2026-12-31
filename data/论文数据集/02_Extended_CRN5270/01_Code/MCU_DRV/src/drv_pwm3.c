/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2020
File name	: drv_pwm3.c
Author	 	: 黄小岩
Version	 	: V0.1
Created Date	：2021/02/03
Function 	: PWM2初始化
Description	: 预置2.7KHz频率.
***************************************************************************/
/*-------------------------------------------------------------------------/
Version Record:
Update List:	V0.0 2020/11/06 (黄小岩)
1.初始模板版本创建.

Update List:	V0.1 2021/02/03 (黄小岩)
1.硬件改板,由SN改为BYD.
**------------------------------------------------------------------------*/

/*include---------------------------------------------------*/
#include "..\MCU_DRV\inc\drv_pwm3.h"
#include "MCU_Init.h"
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/


/*Private Variable------------------------------------------*/
static xdata uint16_t s_PWM3_HighLevel_Set = 0x0000;		//pwm0.高电平控制寄存器.设置值
static xdata uint16_t s_PWM3_LowLevel_Set = 0x0000;			//pwm0.低电平控制寄存器.设置值

/*Function declare------------------------------------------*/

/*Function--------------------------------------------------*/
/*----------Start of program code----------*/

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
void PWM3_Init(void)
{
	/*------PWM3.set------*/
	BUS2_REG_SET(0x33,0x80);		//选择.PWM3
	TRISA &= ~0x01;  //设置为IO输出

	/*------PWM1B.set------*/
//	BUS2_REG_SET(PWM_IO_SEL,(0x38 & (0x02<<3)));	//选择.PWM1B
//	TRISB &= ~0x80;					//PB7.PWM1B GPIO.out

	/*------PWM1C.set------*/
//	BUS2_REG_SET(PWM_IO_SEL,(0x38 & (0x02<<3)));	//选择.PWM1C
//	TRISC &= ~0x08;					//PC3.PWM1C GPIO.out

	PWM3_Set(PWM3_FREQ_SET,50);				//1K,0%
	REG_ADDR = 0;
}
//------------------------------------------------------------------------------//
/*
*@Function	: PWM1_Set
*@Description	: PWM1参数设置
*@param in	: pwm_fre,pwm_ratio
*@param		: [pwm_fre]:频率(Hz);[pwm_ratio]-占空比(%):(0-100)
*@param		: [pwm_fre,pwm_duty]-[4000-110]-[4K,100%];[pwm_fre,pwm_duty]-[2000-50]-[2K,50%]
*@return	: none
*/
//------------------------------------------------------------------------------//
void PWM3_Set(uint32_t pwm_fre,uint8_t pwm_ratio)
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
	
	PWM3_L_L = 0;
	PWM3_L_H = 0;
	PWM3_H_L = 0;
	PWM3_H_H = 0;
	s_PWM3_LowLevel_Set = pwm_l;   //保存.PWM.低电平.设置值
	s_PWM3_HighLevel_Set = pwm_h;  //pwm0.低电平控制寄存器.设置值 
}

//==============================================================================//
/*
*@Function	: PWM3_On
*@Description	: PWM3打开
*@param in	: none
*@param		: none
*@return	: none
*/
//==============================================================================//
void PWM3_On(void)
{
	PWM3_L_L = (uint8_t)(s_PWM3_LowLevel_Set);
	PWM3_L_H = (uint8_t)(s_PWM3_LowLevel_Set >> 8);
	PWM3_H_L = (uint8_t)(s_PWM3_HighLevel_Set);
	PWM3_H_H = (uint8_t)(s_PWM3_HighLevel_Set >> 8);	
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
void PWM3_Off(void)
{
	PWM3_L_L = 0;
	PWM3_L_H = 0;
	PWM3_H_L = 0;
	PWM3_H_H = 0;	
}
/*----------End of program code----------*/
