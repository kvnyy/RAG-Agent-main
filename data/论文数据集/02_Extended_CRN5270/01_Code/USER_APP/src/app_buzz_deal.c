/*************************************************
Copyright: chipsun 2020
File name: app_buzz_deal.c
Author: 
Version: V00
Description:用于给驱动板下发蜂鸣器鸣叫指令

Others:
Log:20200611 初版
*************************************************/
/*include-----------------------------------------------*/
#include "..\USER_APP\inc\app_buzz_deal.h"
#include "..\USER_APP\inc\app_filter_deal.h"
#include "..\USER_APP\inc\app_work_statues.h"
#include "..\USER_APP\inc\app_error_deal.h"
#include "..\USER_HALL\inc\api_pwmbuzz_drv.h"
#include "..\USER_HALL\inc\api_hlpress_sw.h"
#include "..\USER_HALL\inc\api_faucet_protocol.h"
/*define-------------------------------------------------*/
/*报警鸣叫标志*/
enum{
	F_WaterLeakBuz = 0X01,        //漏水故障鸣叫
	F_FilterWarnBuz = 0X02,       //寿命预警鸣叫
	F_FilterEndBuz = 0X04,        //寿命到期鸣叫
	F_WorkOverTimeBuz = 0X08,     //超时故障鸣叫
	F_FreqOnOFFBuz = 0X10,   //泵频繁启停故障鸣叫
	F_LowTempBuz = 0X20,    //低温故障鸣叫
	F_WaterLackBuz = 0x40,  //缺水故障鸣叫
	F_FaucetLinkErr = 0x80, //龙头通讯故障鸣叫
};

#define BUZZDRV_TIMEBASE_MS  (100)   //100MS时机
#define C_BUZTIME    (3*10*60)       //鸣叫3分钟
#define C_INTERVAL_5S (58)           //间隔4s鸣叫3次,包含鸣叫的1S时间，所以是5S,鸣叫1.8S
/*globle variable-----------------------------------------------*/
//xdata uint8_t g_Buzz_CMD = 0;  //显示板下传的蜂鸣器鸣叫指令 

/*private variable---------------------------------------*/
static xdata uint8_t s_Buzz_Time_cnt = 0;  //蜂鸣器计时
static xdata uint8_t s_BuzzCFG_OnTime = 0; //蜂鸣器响的时间，n*0.1S
static xdata uint8_t s_BuzzCFG_OffTime = 0;//蜂鸣器不响的时间，n*0.1S
static xdata uint8_t s_BuzzCFG_Cnt = 0;    //蜂鸣器响的次数 
static xdata uint16_t s_LeakErrorBuzTime = 0;  //漏水故障时蜂鸣器鸣叫的时间
static xdata uint16_t s_OverErrorBuzTime = 0;  //超时故障时蜂鸣器鸣叫的时间
static xdata uint16_t s_FaucetLinkErrBuzTime = 0; //龙头连接通讯故障鸣叫

static xdata uint16_t s_LeakErr_3min_cnt = 0;  //漏水保护3min鸣叫计时
static xdata uint16_t s_FaucetLinkErr_3min_cnt = 0;  //龙头故障鸣叫3min鸣叫计时

static xdata uint8_t s_buzzflag = 0;       //

/*function-----------------------------------------------*/
/*
*@description:各种情况下的蜂鸣器鸣叫
*@param:
*@param:
*@param:
*@return:none
};
*/
void warn_buzz_mainloop(void)
{
//	if (TimeDly_ms(&s_BuzzDrv_TimeDly,BUZZDRV_TIMEBASE_MS) == 1){
//		/*100ms*/
	  if (g_Error_Flag & cf_Error3)
		{/*漏水保护*/
			if(s_LeakErr_3min_cnt < C_BUZTIME)
			{
				s_LeakErr_3min_cnt++;
				if ((s_buzzflag & F_WaterLeakBuz) == 0){      
					s_buzzflag |= F_WaterLeakBuz;
					s_LeakErrorBuzTime = C_INTERVAL_5S;
					BuzzConfig_fun(3,3,3);
				}				
			}
			/*计时鸣叫*/
			if (s_LeakErrorBuzTime){
				s_LeakErrorBuzTime--;
				if (s_LeakErrorBuzTime == 0)
				{
					s_buzzflag &= ~F_WaterLeakBuz;
				}
//				if ((s_ErrorBuzTime%58) == 0){
//					/*(3+3)*3 + 40 //没间隔4S鸣叫0.3S停0.3S，鸣叫3S*/
//					BuzzConfig_fun(3,3,3);
//				}				
			}			
		}
    else if (F_WaterOverTime || (g_Error_Flag & cf_Error1))
		{/*泵超时*/
      s_buzzflag &= ~F_WaterLeakBuz;			
			if ((s_buzzflag & F_WorkOverTimeBuz) == 0){
				s_OverErrorBuzTime = C_BUZTIME;
				s_buzzflag |= F_WorkOverTimeBuz;			
			}
			if (s_OverErrorBuzTime){
				s_OverErrorBuzTime--;
				BuzzConfig_fun(10,10,1);
			}			
		}
		else if (g_Error_Flag & cf_Error2)
		{/*泵频繁启停*/
			s_buzzflag &= ~F_WorkOverTimeBuz;				
      s_buzzflag &= ~F_WaterLeakBuz;			
			if ((s_buzzflag & F_FreqOnOFFBuz) == 0){
				BuzzConfig_fun(10,10,5);
				s_buzzflag |= F_FreqOnOFFBuz;
			}			
		}
		else if (g_Error_Flag & cf_Error8)
		{/*缺水故障*/
			s_buzzflag &= ~F_WorkOverTimeBuz;
      s_buzzflag &= ~F_WaterLeakBuz;
 			s_buzzflag &= ~F_FreqOnOFFBuz;
			if (g_State_SW & WorkStateB0_SWH)
			{//高压开关闭合
				if ((s_buzzflag & F_WaterLackBuz) == 0)
				{
					BuzzConfig_fun(10,10,3);
					s_buzzflag |= F_WaterLackBuz;
				}					
			}
      else
			{
				s_buzzflag &= ~F_WaterLackBuz;
			}				
		}
		else if (g_Error_Flag & cf_Error6)
		{//低温故障
			s_buzzflag &= ~F_WorkOverTimeBuz;			
			s_buzzflag &= ~F_FreqOnOFFBuz;
			s_buzzflag &= ~F_WaterLackBuz;
      s_buzzflag &= ~F_WaterLeakBuz;
			if ((s_buzzflag & F_LowTempBuz) == 0){
				BuzzConfig_fun(10,10,5);
				s_buzzflag |= F_LowTempBuz;
			}			
		}
		else if (g_F_RX_Error)
		{//龙头通讯错误标志
			s_buzzflag &= ~F_WorkOverTimeBuz;			
			s_buzzflag &= ~F_FreqOnOFFBuz;
			s_buzzflag &= ~F_WaterLackBuz;
      s_buzzflag &= ~F_WaterLeakBuz;
			s_buzzflag &= ~F_LowTempBuz;
      if (s_FaucetLinkErr_3min_cnt < C_BUZTIME)
			{
				s_FaucetLinkErr_3min_cnt++;
				if ((s_buzzflag & F_FaucetLinkErr) == 0){      
					s_buzzflag |= F_FaucetLinkErr;
					s_FaucetLinkErrBuzTime = C_INTERVAL_5S;
					BuzzConfig_fun(3,3,3);
				}				
			}				
			/*计时鸣叫*/
			if (s_FaucetLinkErrBuzTime){
				s_FaucetLinkErrBuzTime--;
				if (s_FaucetLinkErrBuzTime == 0)
				{
					s_buzzflag &= ~F_FaucetLinkErr;
				}			
			}				
		}
		else
		{
			s_buzzflag &= ~F_WorkOverTimeBuz;			
			s_buzzflag &= ~F_FreqOnOFFBuz;
			s_buzzflag &= ~F_WaterLackBuz;
      s_buzzflag &= ~F_WaterLeakBuz;
      s_buzzflag &= ~F_FaucetLinkErr;
			s_buzzflag &= ~F_LowTempBuz;
      s_LeakErr_3min_cnt = 0;	
      s_FaucetLinkErr_3min_cnt = 0;			
		}

		/*滤芯寿命到期鸣叫*/
		if (g_State_Work == C_WorkState_Water){
			/*制水状态下*/
			if ((g_F1.state == C_FilterState_2) || (g_F2.state == C_FilterState_2)){
				/*报警*/
				BuzzConfig_fun(3,3,1);
			}
			else if ((g_F1.state == C_FilterState_1) || (g_F2.state == C_FilterState_1)){
				/*预警*/
				if ((s_buzzflag & F_FilterWarnBuz) == 0){
					BuzzConfig_fun(3,10,2);
					s_buzzflag |= F_FilterWarnBuz;
				}
			}
		}
		else{
			s_buzzflag &= ~F_FilterWarnBuz;
		}
		/*驱动*/
		Buzz_100ms_Drv();
//	}
}


