/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2020
File name	: app_beep_deal.c
Author	 	: 黄小岩
Version	 	: V0.2
Created Date	：2021/01/14
Function 	: 蜂鸣器鸣叫声
Description	: none
***************************************************************************/
/*-------------------------------------------------------------------------/
Version Record:
Update List:	V0.0 2020/06/20 (蔡祥建)
1.初始模板版本创建

Update List:	V0.1 2020/10/27 (黄小岩)
1.移植到当前项目
2.编写不同蜂鸣逻辑

Update List:	V0.2 2021/01/14 (黄小岩)
1.更新模板格式
**------------------------------------------------------------------------*/

/*include---------------------------------------------------*/
#include ".\USER_APP\Inc\app_beep_deal.h"
//#include ".\USER_APP\Inc\filter_cal.h"
//#include ".\USER_APP\Inc\app_work_status.h"
//#include ".\USER_APP\Inc\app_error_deal.h"
#include ".\MCU_DRIVER\Inc\drv_pwm0.h"
#include ".\USER_HALL\Inc\time_base.h"
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/
#define BUZZDRV_TIMEBASE_MS  (100)         //100MS时机
#define C_BUZTIME    (3*10*60)             //鸣叫3分钟

/*Private Variable------------------------------------------*/
static xdata TimeDly_t s_BuzzDrv_TimeDly;  //蜂鸣器鸣叫的处理时基

static xdata uint8_t s_Buzz_Time_cnt = 0;  //蜂鸣器计时
static xdata uint8_t s_BuzzCFG_OnTime = 0; //蜂鸣器响的时间，n*0.1S
static xdata uint8_t s_BuzzCFG_OffTime = 0;//蜂鸣器不响的时间，n*0.1S
static xdata uint8_t s_BuzzCFG_Cnt = 0;    //蜂鸣器响的次数 
static xdata uint16_t s_ErrorBuzTime = 0;  //故障时蜂鸣器鸣叫的时间
static xdata uint16_t s_FilterWarnBuzTime = 0;  //预警/报警等待蜂鸣器鸣叫的时间,n*0.1S

//static xdata uint8_t s_buzzflag = 0;       //

/*Function declare------------------------------------------*/
void Bell_Process_fun(void);			//蜂鸣器逻辑处理

/*Function--------------------------------------------------*/
/*----------Start of program code----------*/

//==============================================================================//
/*
*@Function	: Buzz_Drv_mainloop
*@Description	: 蜂鸣器鸣叫驱动.主函数调用	100mS
*@param in	: none
*@param		: none
*@return	: none
*/
//==============================================================================//
void Buzz_Drv_mainloop(void)
{
	if (TimeDly_ms(&s_BuzzDrv_TimeDly,BUZZDRV_TIMEBASE_MS) == 1)
	{
		Bell_Process_fun();		//蜂鸣器逻辑处理
	}
}
//==============================================================================//
/*
*@Function	: BuzzConfig_fun
*@Description	: 蜂鸣器配置程序
*@param in	: beeon_t,beeoff_t,bee_count
*@param		: beeon_t(0~255)  : 蜂鸣器鸣叫的时间 beeon_t*0.1S
*@param		: beeoff_t(0~255) : 蜂鸣器停止的时间 beeoff_t*0.1S
*@param		: bee_count(0~255): 蜂鸣器鸣叫的次数
*@return	: none
*/
//==============================================================================//
void BuzzConfig_fun(uint8_t beeon_t,uint8_t beeoff_t,uint8_t bee_count)
{
	if (s_BuzzCFG_Cnt == 0)			//当前无蜂鸣事件在进行
	{
		s_BuzzCFG_OnTime = beeon_t;
		s_BuzzCFG_OffTime = beeoff_t;
		s_BuzzCFG_Cnt = bee_count;
	}
}
//--------------------------------------------------------------------------
/*
*@Function	: Bell_Process_fun
*@Description	: 蜂鸣器逻辑处理
*@param in	: none
*@param		: none
*@return	: none
*/
//--------------------------------------------------------------------------
void Bell_Process_fun(void)
{
	if (s_BuzzCFG_Cnt)
	{
		s_Buzz_Time_cnt++;
		if (s_Buzz_Time_cnt > (s_BuzzCFG_OnTime + s_BuzzCFG_OffTime))
		{
			s_Buzz_Time_cnt = 0;
			s_BuzzCFG_Cnt--;
		}
		else if (s_Buzz_Time_cnt <= s_BuzzCFG_OnTime)
		{
			PWM0A_On();			//蜂鸣.开
		}
		else
		{
			PWM0A_Off();			//蜂鸣.关
		}
	}
}

/*----------End of program code----------*/
