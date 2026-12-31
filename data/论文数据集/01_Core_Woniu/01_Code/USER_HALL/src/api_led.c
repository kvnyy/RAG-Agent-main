/*************************************************
Copyright: chipsun 2020
File name: api_led.c
Author: 
Version: V00
Description:LED灯扫描驱动

Others:
Log:20201130 初版
*************************************************/
/*include---------------------------------------*/
#include "api_led.h"
/*define----------------------------------------*/
//#define LEDDRV_TIMEBASE_MS  (1)         //1MS中断中调用

/*globle variable-------------------------------*/
LEDdis_T g_LEDdis_1 = {0x00};		       //灯显示变量
uint8_t g_tap_disctl = C_TAP_DISOFF;   //龙头显示控制指令
/*private variable------------------------------*/

/*function--------------------------------------*/

//==============================================================================//
/*
*@Function	: LED_Drv_Out_fun
*@Description	: LED驱动输出函数
*@param in	: 
*@param		: 
*@return	: 
*/
//==============================================================================//
void LED_Drv_Out_fun(void)
{
	//------led.watb.dis------//
	if (g_LEDdis_1.ledbits.b_Led_watb)
	{
		P_LED_WAT_B_ON;		
	}
	else
	{
		P_LED_WAT_B_OFF;
	}
	//------led.watr.dis------//
	if (g_LEDdis_1.ledbits.b_Led_watr)
	{
		P_LED_WAT_R_ON;
	}
	else
	{
		P_LED_WAT_R_OFF;
	}
	//------led.cfb.dis------//
	if (g_LEDdis_1.ledbits.b_Led_cfb)
	{
		P_LED_CF_B_ON;
	}
	else
	{
		P_LED_CF_B_OFF;
	}
	//------led.cfr.dis------//
	if (g_LEDdis_1.ledbits.b_Led_cfr)
	{
		P_LED_CF_R_ON;
	}
	else
	{
		P_LED_CF_R_OFF;
	}
	//------led.rob.dis------//
	if (g_LEDdis_1.ledbits.b_Led_rob)
	{
		P_LED_RO_B_ON;
	}
	else
	{
		P_LED_RO_B_OFF;
	}	
	//------led.ror.dis------//
	if (g_LEDdis_1.ledbits.b_Led_ror)
	{
		P_LED_RO_R_ON;
	}
	else
	{
		P_LED_RO_R_OFF;
	}
	//------led.errb.dis------//
	if (g_LEDdis_1.ledbits.b_led_errb)
	{
		P_LED_ERR_B_ON;
	}
	else
	{
		P_LED_ERR_B_OFF;
	}
	//------led.errr.dis------//
	if (g_LEDdis_1.ledbits.b_led_errr)
	{
		P_LED_ERR_R_ON;
	}
	else
	{
		P_LED_ERR_R_OFF;
	}	
}

//==============================================================================//
/*
*@Function	: TAP_Dis_drv_fun
*@Description	: 龙头LED显示驱动
*@param in	: 
*@param		: 
*@return	: 
*/
//==============================================================================//
void TAP_Dis_drv_fun(void)
{
	switch(g_tap_disctl)
	{
		case C_TAP_DISOFF:
			P_TAP_LED_ORG_H;
		  P_TAP_LED_BLUE_H;
			break;
		case C_TAP_DISORG:
			P_TAP_LED_ORG_H;
		  P_TAP_LED_BLUE_L;
			break;
		case C_TAP_DISBLUE:
			P_TAP_LED_BLUE_H;
		  P_TAP_LED_ORG_L;
		break;
		default :
			P_TAP_LED_ORG_H;
		  P_TAP_LED_BLUE_H;			
			break;
	}
}


