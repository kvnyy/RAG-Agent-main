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
#include "app_buzz_deal.h"
#include "app_filter_deal.h"
#include "app_work_statues.h"
#include "app_error_deal.h"
#include "api_pwmbuzz_drv.h"
#include "api_hlpress_sw.h"
/*define-------------------------------------------------*/
/*报警鸣叫标志*/
enum{
	F_WaterLeakBuz = 0X01,        //漏水故障鸣叫
//	F_FilterWarnBuz = 0X02,       //寿命预警鸣叫
//	F_FilterEndBuz = 0X04,        //寿命到期鸣叫
	F_WorkOverTimeBuz = 0X08,     //超时故障鸣叫
	F_FreqOnOFFBuz = 0X10,        //泵频繁启停故障鸣叫
	F_WifiCnnFailBuz = 0X20,      //WiFi模组联网失败鸣叫
	F_WaterLackBuz = 0x40,        //缺水故障鸣叫
	F_FirstOverTimeBuz = 0x80,    //第一次进入超时报警鸣叫10声
};
/*滤芯寿命鸣叫*/
enum{
	F_F1WarnBuz = 0x01,           //CF滤芯预警鸣叫
	F_F1EndBuz = 0x02,            //CF滤芯到期鸣叫
	F_F2WarnBuz = 0x04,           //CF滤芯预警鸣叫
	F_F2EndBuz = 0x08,            //CF滤芯到期鸣叫	
};

#define BUZZDRV_TIMEBASE_MS  (100)   //100MS时机
/*globle variable-----------------------------------------------*/
//xdata uint8_t g_Buzz_CMD = 0;  //显示板下传的蜂鸣器鸣叫指令 
uint16_t g_OverErr_buz_Inv = 0; //超时故障鸣叫间隔时间
/*private variable---------------------------------------*/
static uint8_t s_buzzflag = 0;       //
static uint8_t s_fwarnflag = 0;      //滤芯寿命标志位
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
			BuzzConfig_fun(5,5,1);	
		}
		else if(g_Error_Flag & cf_Error8)
		{//缺水
			
		}			
    	else if (g_Error_Flag & cf_Error1)
		{/*泵超时*/
      		s_buzzflag &= ~F_WaterLeakBuz;
			if (s_buzzflag & F_FirstOverTimeBuz)
			{//非首次进入报警提示
				if ((s_buzzflag & F_WorkOverTimeBuz) == 0){
					s_buzzflag |= F_WorkOverTimeBuz;
					BuzzConfig_fun(5,5,5);				
				}				
			}
			else
			{//首次进入
				s_buzzflag |= F_FirstOverTimeBuz;
				BuzzConfig_fun(5,5,10);
			}
			if (g_OverErr_buz_Inv >= C_OVERERR_INV30MIN){
				g_OverErr_buz_Inv = 0;
				s_buzzflag &= ~F_WorkOverTimeBuz;
			}			
		}
		else if (g_Error_Flag & cf_Error4)
		{//串货
			BuzzConfig_fun(5,10,1);
		}
		else if (g_Error_Flag & cf_Error5)
		{//没有数据交互
			if ((s_buzzflag & F_WifiCnnFailBuz) == 0)
			{
				s_buzzflag |= F_WifiCnnFailBuz;
				BuzzConfig_fun(10,1,1);				
			}
		}
		else
		{
			/*滤芯寿命到期鸣叫*/
			if (g_State_Work == C_WorkState_Water){
				/*制水状态下*/
				/*滤芯1*/
				if (g_F1.state == C_FilterState_2)
				{//滤芯寿命到期
					if ((s_fwarnflag & F_F1EndBuz) == 0){
						s_fwarnflag |= F_F1EndBuz;
						BuzzConfig_fun(1,1,2);
					}						
				}
				else if (g_F1.state == C_FilterState_1)
				{
					if ((s_fwarnflag & F_F1WarnBuz) == 0){
						BuzzConfig_fun(1,1,2);
						s_fwarnflag |= F_F1WarnBuz;
					}					
				}
				else
				{
					s_fwarnflag &= ~F_F1EndBuz;
					s_fwarnflag &= ~F_F1WarnBuz;
				}
				
				/*滤芯2*/
				if (g_F2.state == C_FilterState_2)
				{//滤芯寿命到期
					if ((s_fwarnflag & F_F2EndBuz) == 0){
						s_fwarnflag |= F_F2EndBuz;
						BuzzConfig_fun(1,1,2);
					}						
				}
				else if (g_F2.state == C_FilterState_1)
				{
					if ((s_fwarnflag & F_F2WarnBuz) == 0){
						BuzzConfig_fun(1,1,2);
						s_fwarnflag |= F_F2WarnBuz;
					}					
				}
				else
				{
					s_fwarnflag &= ~F_F2EndBuz;
					s_fwarnflag &= ~F_F2WarnBuz;
				}				
			}
			else{
				s_fwarnflag = 0x00;
			}			
			s_buzzflag &= ~F_WorkOverTimeBuz;			
			s_buzzflag &= ~F_FreqOnOFFBuz;
			s_buzzflag &= ~F_WaterLackBuz;
      		s_buzzflag &= ~F_WaterLeakBuz;
			s_buzzflag &= ~F_WifiCnnFailBuz;
		}
		/*驱动*/
		Buzz_100ms_Drv();
//	}
}


