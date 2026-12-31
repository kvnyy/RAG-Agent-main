#include "Config.h"
#include "..\USER_HALL\inc\api_hlpress_sw.h"
#include "..\USER_HALL\inc\api_adctds.h"
#include "..\USER_HALL\inc\api_uart_protocol.h"
#include "..\USER_HALL\inc\api_faucet_protocol.h"
#include "..\USER_APP\inc\app_work_statues.h"
#include "..\USER_APP\inc\app_factory_test.h"
#include "..\USER_APP\inc\app_uart_comm.h"
#include "..\USER_APP\inc\app_filter_deal.h"
#include "..\USER_APP\inc\app_data_keep.h"
#include "..\USER_APP\inc\app_filter_deal.h"
#include "..\USER_APP\inc\app_error_deal.h"
#include "..\USER_APP\Inc\app_tds_cal.h"
#include "..\USER_APP\inc\app_buzz_deal.h"
#include "..\USER_APP\inc\app_key_deal.h"
#include "..\USER_APP\inc\app_buzz_deal.h"
#include "..\USER_APP\inc\app_ui_display.h"
#include "..\USER_APP\inc\app_wifi_app.h"
#include "..\USER_HALL\inc\api_pwmbuzz_drv.h"
#include "..\USER_HALL\inc\api_faucet_protocol.h"
#include "..\USER_HALL\inc\api_faucetbuzzer_drv.h"

/**
* @fn void main(void)
* @brief 主函数
* @param 无
* @retval 无
*/
void main(void)
{	
	MCU_Init();
	Uart_Ram_Init();
	Data_read_init();
	/*短鸣一声*/
	BuzzConfig_fun(2,1,1);
	/*龙头蜂鸣器鸣叫一声*/
//	faucet_BuzzConfig_fun(1,1,1);
	/*开总中断*/
  EA = 1;
//	/*测试厂测*/
//	g_factory_en_f = 1;
	/**/
	while(1)
	{
		//清看门狗。
		WDT_CTRL = 7;
	
		#ifdef VolDet_EN
			#if VolDet_EN
				if(Low_Volotage_Flag_Confirm == 0)//进入低电压中断时，定时VolDet_COUNT*(timer0定时)后确认为低电压Low_Volotage_Flag_Confirm = 1
			#endif
		#endif
		{
			#ifdef SNS_NUM
		
				#if SNS_NUM
				//获取按键标志位
					BF7615CMXX_XXXX_Set_Touch_Flag();
				#endif
			#endif
		}
		//建议将项目功能函数定义在Project.c中或新建c文件。
		if(g_f_10ms_timebase)
		{
			g_f_10ms_timebase = 0;
			SwScan_mainloop();
			key_operator_mainloop();
			TDS_ad_scan_mainloop();
			TDS_cal_mainloop();
			filterCal_mainloop();
			Error_Deal_mainloop();
			Uart_Serve_mainloop();
			Time_500ms_Cnt();
			Uart1_TX_Serve_mainloop();
			Uart1_RX_Serve_mainloop();
			Faucet_Key_Serve();
			if ((g_TestMode_Step >= C_FacTest_ValveIN) && ((g_TestMode_Step <= C_FacTest_Motor)))
			{//手动控制阀
				WorkHandle_Control(g_TestMode_Step);
			}
			else
			{//正常工作
				if (!g_factory_en_f)
				{//非厂测模式工作
					WorkScan_mainloop();
				}					
			}
      Uart_WIFI_Mainloop();			
		}
		if(g_f_100ms_timebase)
		{
			g_f_100ms_timebase = 0;
			warn_buzz_mainloop();
			if (!g_factory_en_f)
			{//非厂测模式显示
				LED_Display_mainloop();
        Factory_Enter_fun();				
			}
			else
			{//厂测模式
				Factory_deal_MainloopFun();
			}
			faucetBuzz_100ms_Drv();				
			Dust_Uart_Linklost_fun();
			if ((g_FilterAcc_CMD & C_Disp_AccTF) == 0x00)
			{
				Data_save_mainloop();			
			}
		}
		/*1S的时基*/
		if(g_f_1s_timebase)
		{
			g_f_1s_timebase = 0;
			/*1S时间计时*/
			g_F1.sec++;
			g_F2.sec++;
//			g_F3.sec++;
//			if (g_State_Work == C_WorkState_Water)
//			{
////				g_F1.Liter++;
//				g_F2.Liter++;
////				g_F3.Liter++;
//			}
			WorkTime_1S_callback();
		}
	}			
}