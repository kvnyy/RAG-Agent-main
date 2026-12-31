/*************************************************
Copyright: chipsun 2020
File name: api_tap.c
Author: 
Version: V00
Description:龙头灯驱动,总共有2种龙头驱动，一种是带霍尔的龙头，一种是JD-41龙头
2种龙头共用一个电路
Others:
Log:20201130 初版
*************************************************/
/*include---------------------------------------*/
#include "..\USER_HALL\inc\api_tap.h"
#include "..\USER_HALL\inc\api_hlpress_sw.h"
/*define----------------------------------------*/
#define C_HALLFILTER  (100/5)                //霍尔开关消抖时间，5ms时基

/*globle variable-------------------------------*/
xdata uint8_t g_tapled_dis = C_TAPLED_NONE;  //龙头灯显示颜色

/*private variable------------------------------*/
static xdata uint8_t s_HallFilter_High = 0;	//高电平滤波
static xdata uint8_t s_HallFilter_Low = 0;  //低电平滤波
/*function--------------------------------------*/
/*jd-41的龙头驱动的龙头驱动*/
//==============================================================================//
/*
*@Function	: TapJd_41_led_drv
*@Description	:JD-41龙头灯驱动
*@param in	: 
*@param		: 
*@return	: 
*/
//==============================================================================//
void TapJd_41_led_drv(void)
{
	if (g_tapled_dis == C_TAPLED_Y)
	{//净水TDS值超标时
		P_TAP_Y_ON;
		P_TAP_W_HALL_OFF;
	}
	else
	{//净水TDS合格时
		P_TAP_Y_ON;
		P_TAP_W_HALL_ON;
    P_SW1_Y_ON;		
	}		
}


/*带霍尔的龙头驱动*/
//==============================================================================//
/*
*@Function	: TapHall_check_mainloop
*@Description	:霍尔信号检测 
*@param in	: 
*@param		: 
*@return	: 
*/
//==============================================================================//
void TapHall_check_mainloop(void)
{
	/*信号改为输入，因为是跟jd-41龙头的输出脚共用*/
	P_TAP_W_HALL_IN;
	/**/
	if (P_TAP_W_HALL == 0){
		/*霍尔开关低电平消抖*/
		s_HallFilter_High = 0;
		s_HallFilter_Low++;
		if (s_HallFilter_Low > C_HALLFILTER){
			s_HallFilter_Low = C_HALLFILTER;
			g_State_SW |= WorkStateB0_TapHall;
		}
	}
	else{
		s_HallFilter_Low = 0;
		s_HallFilter_High++;
		if (s_HallFilter_High > C_HALLFILTER){
			s_HallFilter_High = C_HALLFILTER;
			g_State_SW &= ~WorkStateB0_TapHall;
		}
	}	
}
//==============================================================================//
/*
*@Function	: TapHall_led_drv
*@Description	:带霍尔龙头灯驱动
*@param in	: 
*@param		: 
*@return	: 
*/
//==============================================================================//
void TapHall_led_drv(void)
{
	if (g_tapled_dis == C_TAPLED_Y)
	{//
		P_SW1_Y_ON;
		P_SW2_W_OFF;
	}
	else if(g_tapled_dis == C_TAPLED_W)
	{
		P_SW2_W_ON;
		P_SW1_Y_OFF;
	}
	else
	{//熄灭，全部高给霍尔供电
		P_SW1_Y_ON;
		P_SW2_W_ON;
	}
}