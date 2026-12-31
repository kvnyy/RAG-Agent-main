/*************************************************
Copyright: chipsun 2020
File name: ui_display.c
brief 界面显示
Author: 
Version: V00
Description:

Others:
Log:20200611 初版
*************************************************/
/*include---------------------------------------*/
#include "..\MCU_DRV\inc\drv_valve.h"
#include "..\USER_HALL\inc\api_led.h"
#include "..\USER_HALL\inc\api_adctds.h"
#include "..\USER_HALL\inc\api_uart_protocol.h"
#include "..\USER_APP\inc\app_factory_test.h"
#include "..\USER_APP\Inc\app_tds_cal.h"
#include "..\USER_APP\inc\app_work_statues.h"
#include "..\USER_APP\inc\app_error_deal.h"
#include "..\USER_HALL\inc\api_hlpress_sw.h"
#include "..\USER_APP\Inc\app_key_deal.h"
//#include "..\USER_APP\inc\app_filter_deal.h"
//#include "..\USER_APP\inc\app_ui_display.h"
//#include "..\USER_HALL\inc\api_pwmbuzz_drv.h"
//#include "..\USER_HALL\inc\api_hlpress_sw.h"
//#include "..\USER_HALL\inc\api_flow_deal.h"
//#include "..\USER_HALL\inc\api_faucet_protocol.h"
//#include "..\USER_HALL\inc\api_faucetbuzzer_drv.h"
/*define----------------------------------------*/
#define C_ENTER_FACTIME_10S   100  //上电10S进入厂测模式

/*Groble variable------------------------------*/
xdata uint8_t g_Autufactory_step = C_FACTEST_STP0;  //WiFi灯状态
xdata uint8_t g_test_tds_chk = 0;   //tds测试

bit g_factory_en_f = 0;    //进入厂测使能
bit g_fac_uart_ok_f = 0;   //厂测小板的串口OK
bit g_factap_uart_ok_f = 0;   //龙头的串口OK
bit g_facwifi_uart_ok_f = 0;  //wifi的串口OK
bit g_facK1_opt_f = 0;     //K1按键操作
bit g_facK2_opt_f = 0;     //K2按键操作
bit g_facK3_opt_f = 0;     //K3按键操作
bit g_facK4_opt_f = 0;     //K4按键操作
/*Private Variable-----------------------------*/
static xdata uint8_t s_fact_time = 0; //时间计时
static xdata uint8_t s_hipresfilter_time = 0; //高压开关滤波
static xdata uint8_t s_fact_tds_chk = 0; //TDS的测试计数
static xdata uint8_t s_Fact_Enter_time = C_ENTER_FACTIME_10S; //
/**
*@ Description:进入厂测模式使能
* Factory_Enter_fun();
* @param req - none
* @param ind - none
* @return none
*/
void Factory_Enter_fun(void)
{
	if (s_Fact_Enter_time)
	{
		s_Fact_Enter_time--;
		if (g_TestMode_Step == C_FacTest_FacEn)
		{
			g_factory_en_f = 1;
			s_Fact_Enter_time = 0;
		}
	}
}
/**
*@ Description:LED灯显示，时基100ms
* Factory_deal_MainloopFun();
* @param req - none
* @param ind - none
* @return none
*/
void Factory_deal_MainloopFun(void)
{
	xdata uint16_t d_WaterAD_temp = 0;
	if (g_factory_en_f)
	{//进入厂测
		g_LEDdis_1.byte = 0;
		g_LEDdis_2.byte = 0;
		/*清除漏报故障，防止误触发*/
		g_Error_Flag &= (~cf_Error3);
		switch(g_Autufactory_step)
		{
			case C_FACTEST_STP0:
				/*灯显*/
			  g_LEDdis_1.byte = 0xff;
			  g_LEDdis_2.byte = 0xff;
			  /*阀全部关闭*/
			  P_RO_BUMP_OFF;
			  P_GARRETNIGHT_VALVE_OFF;
			  P_WAST_VALVE_OFF;
				P_PURE_VALVE_OFF;
			  P_CLEAN_VALVE_OFF;
			  s_fact_time++;
        if (s_fact_time >= 10)
				{//等待1S
					s_fact_time = 0;
					g_Autufactory_step = C_FACTEST_STP1;
				}				
				break;
			case C_FACTEST_STP1:
				/*版本号*/
				if (g_fac_uart_ok_f)
				{
					g_fac_uart_ok_f = 0;
					g_Autufactory_step = C_FACTEST_STP2;
				}
				break;
			case C_FACTEST_STP2:
				/*龙头串口测试*/
			  if (g_factap_uart_ok_f)
				{
					g_factap_uart_ok_f = 0;
					g_Autufactory_step = C_FACTEST_STP3;
				}
				break;
			case C_FACTEST_STP3:
				/*WiFi串口测试*/
			  if (g_facwifi_uart_ok_f)
				{
					g_facwifi_uart_ok_f = 0;
					g_Autufactory_step = C_FACTEST_STP4;
				}
				s_fact_tds_chk = 0;
				break;
			case C_FACTEST_STP4:
				/*TDS检测*/
				g_State_Work = C_WorkState_Water;	
        d_WaterAD_temp = Get_WaterLeak_12bitAD();
        s_fact_tds_chk = 0;			
			  if ((TDSOUT_Param.Temperature >= C_TDSTEMP_MIN_VAL) && (TDSOUT_Param.Temperature <= C_TDSTEMP_MAX_VAL))
				{//出水TDS温度
					s_fact_tds_chk |= C_TDSOUT_TEMP_OK;
				}
			  if ((TDSOUT_Param.TDS_Value >= C_TDS_MIN_VAL) && (TDSOUT_Param.TDS_Value <= C_TDS_MAX_VAL))
				{//出水TDS温度
					s_fact_tds_chk |= C_TDSOUT_VAL_OK;
				}	
			  if ((TDSIN_Param.Temperature >= C_TDSTEMP_MIN_VAL) && (TDSIN_Param.Temperature <= C_TDSTEMP_MAX_VAL))
				{//进水水TDS温度
					s_fact_tds_chk |= C_TDSIN_TEMP_OK;
				}
			  if ((TDSIN_Param.TDS_Value >= C_TDS_MIN_VAL) && (TDSIN_Param.TDS_Value <= C_TDS_MAX_VAL))
				{//进水TDS温度
					s_fact_tds_chk |= C_TDSIN_VAL_OK;
				}
				if ((d_WaterAD_temp >= C_WATERAD_MIN) && (d_WaterAD_temp <= C_WATERAD_MAX))
				{//漏水保护开关
					s_fact_tds_chk |= C_WATAD_VAL_OK;
				}
        if (s_fact_tds_chk == C_TDSCHK_OK)
        {
					g_Autufactory_step = C_FACTEST_STP5;
					s_fact_tds_chk = 0;
					g_WaterTime_pulse = 0;
					g_SingClenWat_pulse = 0;
				}					
				break;
			case C_FACTEST_STP5:
				/*流量检测*/
			  s_fact_time++;
			  if (s_fact_time >= 20)
				{
					s_fact_time = 0;
					if ((g_WaterTime_pulse >= C_PURPULSE_MIN) && (g_WaterTime_pulse <= C_PURPULSE_MAX))
					{
						s_fact_tds_chk |= 0x01;
					}
					if ((g_SingClenWat_pulse >= C_CLENPULSE_MIN) && (g_SingClenWat_pulse <= C_CLENPULSE_MAX))
					{
						s_fact_tds_chk |= 0x02;
					}	
					g_test_tds_chk = s_fact_tds_chk;
          if (s_fact_tds_chk == 0x03)	
          {
						s_fact_tds_chk = 0;
						g_Autufactory_step = C_FACTEST_STP6;
					}	
          else
          {
						g_WaterTime_pulse = 0;
						g_SingClenWat_pulse = 0;
						s_fact_tds_chk = 0;
					}						
				}
				break;
			case C_FACTEST_STP6:
				/*等待按键操作*/
			  g_LEDdis_2.bits.b_Led_wat = 1;
			  s_fact_time++;
			  if (s_fact_time >= 10)
				{
					s_fact_time = 0;
				}
				else if (s_fact_time >= 5)
				{
					g_LEDdis_1.bits.b_Led_rog = 1;
				}
				else 
				{
					g_LEDdis_1.bits.b_led_ror = 1;
				}
			  /*K1操作*/
				if (g_facK1_opt_f)
				{
					g_facK1_opt_f = 0;
					s_fact_time = 0;
					g_Autufactory_step = C_FACTEST_STP7;
				}
				break;      				
			case C_FACTEST_STP7:
				/*K1按键操作*/
			  g_LEDdis_2.bits.b_Led_wat = 1;
			  g_LEDdis_1.bits.b_Led_rob = 1;
			  s_fact_time++;
			  if (s_fact_time >= 10)
				{
					s_fact_time = 0;
				}
				else if (s_fact_time >= 5)
				{
					g_LEDdis_1.bits.b_Led_cfg = 1;
				}
				else 
				{
					g_LEDdis_1.bits.b_Led_cfr = 1;
				}
			  /*K2操作*/
				if (g_facK2_opt_f)
				{
					g_facK2_opt_f = 0;
					s_fact_time = 0;
					g_Autufactory_step = C_FACTEST_STP8;
				}			  
				break;
			case C_FACTEST_STP8:
				/*K2按键操作*/
			  g_LEDdis_2.bits.b_Led_wat = 1;
			  g_LEDdis_1.bits.b_Led_rob = 1;
			  g_LEDdis_1.bits.b_Led_cfb = 1;
			  s_fact_time++;
			  if (s_fact_time >= 10)
				{
					s_fact_time = 0;
				}
				else if (s_fact_time >= 5)
				{
					g_LEDdis_2.bits.b_Led_erg = 1;
				}
				else 
				{
					g_LEDdis_2.bits.b_Led_err = 1;
				}
			  /*K3操作*/
				if (g_facK3_opt_f)
				{
					g_facK3_opt_f = 0;
					s_fact_time = 0;
					g_Autufactory_step = C_FACTEST_STP9;
				}			  
				break;	
			case C_FACTEST_STP9:
				/*K3按键操作*/
			  g_LEDdis_2.bits.b_Led_wat = 1;
			  g_LEDdis_1.bits.b_Led_rob = 1;
			  g_LEDdis_1.bits.b_Led_cfb = 1;
			  g_LEDdis_2.bits.b_Led_erb = 1;
			  s_fact_time++;
			  if (s_fact_time >= 10)
				{
					s_fact_time = 0;
				}
				else if (s_fact_time >= 5)
				{
					g_LEDdis_2.bits.b_Led_wifi = 1;
				}
			  /*K4操作*/
				if (g_facK4_opt_f)
				{
					g_facK4_opt_f = 0;
					s_fact_time = 0;
					g_Autufactory_step = C_FACTEST_STP10;
				}			
				break;	
			case C_FACTEST_STP10:
				/*K4按键操作*/			
			  g_LEDdis_2.bits.b_Led_wat = 1;
			  g_LEDdis_1.bits.b_Led_rob = 1;
			  g_LEDdis_1.bits.b_Led_cfb = 1;
			  g_LEDdis_2.bits.b_Led_erb = 1;
			  g_LEDdis_2.bits.b_Led_wifi = 1;

			  /*高压开关操作操作*/
				if (P_HIGHTSW_CHK == 0)
				{
          s_hipresfilter_time++;
					if (s_hipresfilter_time >= 3)
					{
						s_hipresfilter_time = 0;
						s_fact_time = 0;
					  g_Autufactory_step = C_FACTEST_STP11;
					}
				}
        else
        {
					if (s_hipresfilter_time)
					{
						s_hipresfilter_time--;
					}
				}					
				break;
			case C_FACTEST_STP11:
				/*高压开关操作*/
			  s_fact_time++;
			  if (s_fact_time >= 40)
				{
					s_fact_time = 0;
				}
				else if (s_fact_time <= 8)
				{
					P_RO_BUMP_OFF;
					P_GARRETNIGHT_VALVE_OFF;
					P_WAST_VALVE_OFF;
					P_PURE_VALVE_ON;
					P_CLEAN_VALVE_OFF;					
				}
				else if (s_fact_time <= 16)
				{
					P_RO_BUMP_OFF;
					P_GARRETNIGHT_VALVE_OFF;
					P_WAST_VALVE_OFF;
					P_PURE_VALVE_OFF;
					P_CLEAN_VALVE_ON;					
				}
				else if (s_fact_time <= 24)
				{
					P_RO_BUMP_OFF;
					P_GARRETNIGHT_VALVE_ON;
					P_WAST_VALVE_OFF;
					P_PURE_VALVE_OFF;
					P_CLEAN_VALVE_OFF;					
				}
				else if (s_fact_time <= 32)
				{
					P_RO_BUMP_OFF;
					P_GARRETNIGHT_VALVE_OFF;
					P_WAST_VALVE_ON;
					P_PURE_VALVE_OFF;
					P_CLEAN_VALVE_OFF;						
				}
				else
				{
					P_RO_BUMP_ON;
					P_GARRETNIGHT_VALVE_OFF;
					P_WAST_VALVE_OFF;
					P_PURE_VALVE_OFF;
					P_CLEAN_VALVE_OFF;					
				}
				/*恢复出厂设置*/
				g_RstFilter_cmd |= C_RST_ALL_FILTER;				
				break;
      default :
				break;				
		}
		/*LED驱动*/
		LED_Drv_Out_fun();    		
	}
 
}

