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
#include "..\USER_HALL\inc\api_led.h"
/*define----------------------------------------*/
#define LEDDRV_TIMEBASE_MS  (1)         //1MS中断中调用

/*globle variable-------------------------------*/
xdata LED_DISP1_T g_LEDdis_1 = {0x00};  //显示板上的灯
xdata LED_DISP2_T g_LEDdis_2 = {0x00};  //显示板上的灯
xdata TAP_DISP_T g_LEDdis_Tap = {0x00}; //龙头板上的灯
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
	//------Led.cfb.dis------//
	if (g_LEDdis_1.bits.b_Led_cfb)
	{
		P_LED_CF_B_ON;
	}
	else
	{
		P_LED_CF_B_OFF;
	}
	//------Led.cfg.dis------//
	if (g_LEDdis_1.bits.b_Led_cfg)
	{
		P_LED_CF_G_ON;
	}
	else
	{
		P_LED_CF_G_OFF;
	}	
	//------Led.cfr.dis------//
	if (g_LEDdis_1.bits.b_Led_cfr)
	{
		P_LED_CF_R_ON;
	}
	else
	{
		P_LED_CF_R_OFF;
	}
	//------Led.rob.dis------//
	if (g_LEDdis_1.bits.b_Led_rob)
	{
		P_LED_RO_B_ON;
	}
	else
	{
		P_LED_RO_B_OFF;
	}
	//------Led.rog.dis------//
	if (g_LEDdis_1.bits.b_Led_rog)
	{
		P_LED_RO_G_ON;
	}
	else
	{
		P_LED_RO_G_OFF;
	}	
	//------Led.ror.dis------//
	if (g_LEDdis_1.bits.b_led_ror)
	{
		P_LED_RO_R_ON;
	}
	else
	{
		P_LED_RO_R_OFF;
	}
	//------Led.erb.dis------//
	if (g_LEDdis_2.bits.b_Led_erb)
	{
		P_LED_ERR_B_ON;
	}
	else
	{
		P_LED_ERR_B_OFF;
	}
	//------Led.erg.dis------//
	if (g_LEDdis_2.bits.b_Led_erg)
	{
		P_LED_ERR_G_ON;
	}
	else
	{
		P_LED_ERR_G_OFF;
	}
	//------Led.err.dis------//
	if (g_LEDdis_2.bits.b_Led_err)
	{
		P_LED_ERR_R_ON;
	}
	else
	{
		P_LED_ERR_R_OFF;
	}
	//------Led.wifi.dis------//
	if (g_LEDdis_2.bits.b_Led_wifi)
	{
		P_LED_WIFI_B_ON;
	}
	else
	{
		P_LED_WIFI_B_OFF;
	}
	//------Led.water.dis------//
	if (g_LEDdis_2.bits.b_Led_wat)
	{
		P_LED_WATER_B_ON;
	}
	else
	{
		P_LED_WATER_B_OFF;
	}		
}

/*
*@description:龙头灯驱动函数
*@param:none    
*@param:none
*@return:none
};
*/
void LED_Taps_Drv(void)
{
	/*龙头蓝灯*/
	if (g_LEDdis_Tap.bits.b_tapled_b)
	{
		P_LED_TAP_B_ON;
	}
	else
	{
		P_LED_TAP_B_OFF;
	}
	/*龙头黄灯*/
	if (g_LEDdis_Tap.bits.b_tapled_g)
	{
		P_LED_TAP_Y_ON;
	}
	else
	{
		P_LED_TAP_Y_OFF;
	}
	/*龙头红灯*/
	if (g_LEDdis_Tap.bits.b_tapled_r)
	{
		P_LED_TAP_R_ON;
	}
	else
	{
		P_LED_TAP_R_OFF;
	}	
}
