/*************************************************
Copyright: chipsun 2020
File name: api_flow_deal.c
Author: 
Version: V00
Description:流量计信号判断

Others:
Log:
*************************************************/
/*include-------------------------------------------------*/
#include "..\USER_HALL\inc\api_flow_deal.h"
#include "..\USER_APP\inc\app_filter_deal.h"
#include "..\USER_APP\inc\app_work_statues.h"
#include "..\USER_HALL\inc\api_hlpress_sw.h"
#include "..\USER_APP\inc\app_error_deal.h"
#include "..\USER_APP\inc\app_factory_test.h"
/*define--------------------------------------------------*/
//#define C_2MS_TIEMR      11            //185US的定时 
//#define C_FLOWON_CHKTIMER 492          //1S,2ms时基
//#define C_FLOWON_CHKCNT  12            //流量检测次数
//#define C_FLOWON_CHKFILTER  2          //流量检测低电平消抖
/*globle variable------------------------------------------*/


/*globle bit------------------------------------------*/

/*private variable----------------------------------------*/
//static xdata uint8_t s_FlowChkFilter_H = 0;	//流量检测高电平
//static xdata uint8_t s_FlowChkFilter_L = 0; //流量检测低电平
//static xdata uint16_t s_FlowOn_ChkTimer = 0; //检测是否有流量
//static xdata uint8_t s_FlowOn_ChkCnt = 0; //有流量的检测次数
static xdata uint8_t s_OutFlow_Filter = 0;  //出水流量计滤波
static xdata uint8_t s_InFlow_Filter = 0;   //进水流量计滤波

//static xdata uint8_t s_2ms_count = 0; //2ms的定时器计时
/*function------------------------------------------------*/

/**
*@ Description:流量计的检测，在185us中断实际里面调用
* @param req - none
* @param ind - none
* @return none
*/
void Flow_Chk_isr(void)
{
	/*出水流量检测*/
	s_OutFlow_Filter <<= 1;
	if (P_FLOW_CHK == 0)
	{//低电平，待机是高电平
		s_OutFlow_Filter |= 0x01;
	}
	else
	{
		s_OutFlow_Filter &= 0xfe;
	}
	
	if ((s_OutFlow_Filter & 0x0f) == 0x0c)
	{//流量信号
		if ((g_State_Work == C_WorkState_Water) || (g_State_Work == C_WorkState_FClrWarn))		// 制水的时候,计算流量
		{
			if (g_State_Work == C_WorkState_Water)
			{
				if ((g_State_SW & WorkStateB0_ClenWat_SW) == 0)
				{//净水
					g_F1.Liter++;						
				}
				g_F2.Liter++;				
			}
			/*超时的流量*/
			g_WaterTime_pulse++;				
		}			
	}
	
	/*进水流量检测*/
	s_InFlow_Filter <<= 1;
	if (P_INFLOW_CHK == 0)
	{//低电平，待机是高电平
		s_InFlow_Filter |= 0x01;
	}
	else
	{
		s_InFlow_Filter &= 0xfe;
	}
	
	if ((s_InFlow_Filter & 0x0f) == 0x0c)
	{//净水流量信号
		 if (!g_factory_en_f)
		 {
			 if (g_State_SW & WorkStateB0_ClenWat_SW)	
			 {//
//				 g_F1.Liter++;
				 g_Flife_L++;
				 g_SingClenWat_pulse++;
			 }			 
		 }
		 else
		 {//厂测模式下有脉冲信号要计数
				g_SingClenWat_pulse++;			 
		 }
	}		
}




