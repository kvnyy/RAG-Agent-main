/*************************************************
Copyright: chipsun 2020
File name: api_hlpress_sw.c
Author:
Version: V00
Description:高低压开关信号判断

Others:
Log:
*************************************************/
/*include-------------------------------------------------*/
#include "api_hlpress_sw.h"
#include "app_work_statues.h"
#include "app_filter_deal.h"
// #include "app_ui_display.h"

/*define--------------------------------------------------*/
#define C_SWFILTER (100 / 10)	// 开关消抖时间
#define C_HALLFILTER (100 / 10) // 霍尔信号滤波
/*globle variable------------------------------------------*/
/*高低压开关状态*/
uint8_t g_State_SW = 0; // 驱动开关状态

/*private variable----------------------------------------*/
static uint8_t s_SwFilterEn_High = 0; // 滤波
static uint8_t s_SwFilterDn_High = 0;

static uint8_t s_SwFilterEn_Low = 0; // 滤波
static uint8_t s_SwFilterDn_Low = 0;

static uint8_t s_Taphall_Hfilter = 0; // 霍尔高电平滤波
static uint8_t s_Taphall_Lfilter = 0; // 霍尔低电平滤波
/*function------------------------------------------------*/

/**
 *@ Description:高压开关状态判断,在4ms的函数里面循环
 * @param req - none
 * @param ind - none
 * @return none
 */
void SwScan_mainloop(void)
{
	/*高压开关*/
	if (P_HIGHTSW_CHK_READ() == 0)
	{
		/*高压开关消抖*/
		s_SwFilterDn_High = 0;
		s_SwFilterEn_High++;
		if (s_SwFilterEn_High > C_SWFILTER)
		{
			s_SwFilterEn_High = C_SWFILTER;
			g_State_SW |= WorkStateB0_SWH;
			if (!g_work_usr_flag.bits.g_f_Hsw_hlevel)
			{
				g_usagecounttotal++;
				g_usagecountdaily++;
				g_work_usr_flag.bits.g_f_Hsw_hlevel = 1;
			}
		}
	}
	else
	{
		s_SwFilterEn_High = 0;
		s_SwFilterDn_High++;
		if (s_SwFilterDn_High > C_SWFILTER)
		{
			s_SwFilterDn_High = C_SWFILTER;
			g_State_SW &= ~WorkStateB0_SWH;
			g_work_usr_flag.bits.g_f_Hsw_hlevel = 0;
		}
	}

	/*低压开关*/
	//	g_State_SW |= WorkStateB0_SWL;
	if (P_LOWSW_CHK_READ() == 0)
	{
		s_SwFilterDn_Low = 0;
		s_SwFilterEn_Low++;
		if (s_SwFilterEn_Low > C_SWFILTER)
		{
			s_SwFilterEn_Low = C_SWFILTER;
			g_State_SW |= WorkStateB0_SWL;
		}
	}
	else
	{
		s_SwFilterEn_Low = 0;
		s_SwFilterDn_Low++;
		if (s_SwFilterDn_Low > C_SWFILTER)
		{
			s_SwFilterDn_Low = C_SWFILTER;
			g_State_SW &= ~WorkStateB0_SWL;
		}
	}

	/*龙头霍尔信号*/
	if (P_TAP_LED_HALL_READ() == 0)
	{ // 霍尔信号有效
		s_Taphall_Hfilter = 0;
		s_Taphall_Lfilter++;
		if (s_Taphall_Lfilter > C_HALLFILTER)
		{
			s_Taphall_Lfilter = C_HALLFILTER;
			g_State_SW |= WorkStateB0_TapHall;
		}
	}
	else
	{ // 龙头霍尔关闭
		s_Taphall_Lfilter = 0;
		s_Taphall_Hfilter++;
		if (s_Taphall_Hfilter > C_HALLFILTER)
		{
			s_Taphall_Hfilter = C_HALLFILTER;
			g_State_SW &= ~WorkStateB0_TapHall;
		}
	}
}
