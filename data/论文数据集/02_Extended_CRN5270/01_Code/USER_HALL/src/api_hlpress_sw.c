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
#include "..\USER_HALL\inc\api_hlpress_sw.h"
#include "..\USER_HALL\inc\api_faucet_protocol.h"
/*define--------------------------------------------------*/
#define C_SWFILTER  (100/10)              //开关消抖时间
/*globle variable------------------------------------------*/
/*高低压开关状态*/
xdata uint8_t g_State_SW = 0;    //驱动开关状态

bit g_TapPur_sw = 0;        //龙头控制开纯水
bit g_TapClean_sw = 0;      //龙头控制开净水
/*private variable----------------------------------------*/
static xdata uint8_t s_SwFilterEn_High = 0;	//滤波
static xdata uint8_t s_SwFilterDn_High = 0;

static xdata uint8_t s_SwFilterEn_Low = 0;	//滤波
static xdata uint8_t s_SwFilterDn_Low = 0;
/*function------------------------------------------------*/

/**
*@ Description:高压开关状态判断,在4ms的函数里面循环
* @param req - none
* @param ind - none
* @return none
*/
void SwScan_mainloop(void)
{
//	/*高压开关*/
//	if (P_HIGHTSW_CHK == 0){
//		/*高压开关消抖*/
//		s_SwFilterDn_High = 0;
//		s_SwFilterEn_High++;
//		if (s_SwFilterEn_High > C_SWFILTER){
//			s_SwFilterEn_High = C_SWFILTER;
//			g_State_SW |= WorkStateB0_SWH;
//		}
//	}
//	else{
//		s_SwFilterEn_High = 0;
//		s_SwFilterDn_High++;
//		if (s_SwFilterDn_High > C_SWFILTER){
//			s_SwFilterDn_High = C_SWFILTER;
//			g_State_SW &= ~WorkStateB0_SWH;
//		}
//	}
	if (g_F_OutWater && (g_LifeWater == 2))
	{//出直饮水
		g_TapPur_sw = 1;
	}
	else
	{
		g_TapPur_sw = 0;
	}
	/*龙头控制出水*/
	if (g_TapPur_sw)
	{//龙头控制使能
		g_State_SW |= WorkStateB0_SWH;
	}
	else
	{//龙头控制关闭
		g_State_SW &= ~WorkStateB0_SWH;
	}
	
	/*低压开关*/
	g_State_SW |= WorkStateB0_SWL;
	
	if (g_F_OutWater && (g_LifeWater == 1))
	{//出直饮水
		g_TapClean_sw = 1;
	}
	else
	{
		g_TapClean_sw = 0;
	}	
	/*净水控制出水*/
	if (g_TapClean_sw)
	{//净水控制
		g_State_SW |= WorkStateB0_ClenWat_SW;
	}
	else
	{//净水关闭
		g_State_SW &= ~WorkStateB0_ClenWat_SW;
	}
//	if(P_LOWSW_CHK == 0){
//		s_SwFilterDn_Low = 0;
//		s_SwFilterEn_Low++;
//		if(s_SwFilterEn_Low > C_SWFILTER){
//			s_SwFilterEn_Low = C_SWFILTER;
//			g_State_SW |= WorkStateB0_SWL;
//		}
//	}
//	else
//	{
//		s_SwFilterEn_Low = 0;
//		s_SwFilterDn_Low++;
//		if(s_SwFilterDn_Low > C_SWFILTER){
//			s_SwFilterDn_Low = C_SWFILTER;
//			g_State_SW &= ~WorkStateB0_SWL;
//		}
//	}
}




