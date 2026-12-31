/*************************************************
Copyright: chipsun 2021
File name: wifi_app.c
Author: 
Version: V00
Description:wifi应用模块

Others:
Log:20200611 初版
*************************************************/
/*include---------------------------------------*/
#include "..\USER_APP\inc\app_wifi_app.h"
#include "..\USER_HALL\inc\time_base.h"
#include "..\USER_HALL\Inc\jdjz_protocol.h"
#include "..\USER_APP\inc\app_key_deal.h"
#include "..\USER_APP\inc\app_work_statues.h"
#include "..\USER_APP\inc\app_error_deal.h"
#include "..\USER_APP\inc\app_filter_deal.h"
#include "..\USER_HALL\inc\jdjz_protocol.h"

/*define---------------------------------------*/
/*15MS时机*/
#define UARTSCAN_WIFI_TIMEBASE_MS  (15)        
#define DEVDATA_SENDTIME      (10000/UARTSCAN_WIFI_TIMEBASE_MS)

/*1分钟时基*/
//#define C_WIFIRESTART_TIME   180   //wifi模组的重启时间3小时

//static xdata TimeDly_t s_UartScan_WIFI_TimeDly;     //wifi串口扫描时基
/*globle variable------------------------------*/
xdata WIFIAPP_Flag_T g_WIFIAPP_f = {0x00};      //WIFIapp使用的标志位
xdata WIFIFLASH_Flag_T g_WIFIFLASH_f = {0x00};  //WiFi上报冲洗状态的锁存位
//xdata uint8_t g_Wifitimebase_1s = 0; //1计时时基
//xdata uint16_t g_WifiCfg_delay = 0; //配网延时5S计时
xdata WIFIUSE_Flag_T g_WIFIUse_flag = {0x00};//wifi使用的标志位 = {0x00};//wifi使用的标志位

xdata uint8_t g_WifiFlash_Sta = 0;  //冲洗状态
/*globle bit------------------------------------*/

/*Private function-----------------------------*/
//static xdata uint16_t s_DevData_Send_Time;     //设备发送时间 
static xdata s_State_Work_wifi = 0;		         // RO机工作状态
static xdata uint8_t s_Error_flag_wifi = 0x00; //

static xdata uint8_t s_WifiApp_timebase = 0;   //WIFIAPP调用的时基
//static xdata CS_TwoByte_Type Int_WifiAppBuff1 = {0x0000};//中间计算变量
//static xdata uint8_t s_WifiRestar_cnt = 0; //wifi模组重启时间计时
/*function-------------------------------------*/
/**
*@ Description:Wifi 串口处理函数
* @param req - none
* @param ind - none
* @return none
*/
void Uart_WIFI_Mainloop(void)
{
	 s_WifiApp_timebase++;
   if (s_WifiApp_timebase >= 3)
	 {//30S时基调用一次
		 s_WifiApp_timebase = 0;
//    if (g_Wifi_CNNSta >= WIFICNN_SUC)
		{//WiFi上报数据处理
			/*处理冲洗状态*/
//			if (g_Force_ClrTimer == 0)
//			{//强制冲洗时间完成
//				if (g_WIFIFLASH_f.bits.b_flash_roclr)
//				{//RO膜有复位的时候,5min结束就要清CF复位
//					g_WIFIFLASH_f.bits.b_flash_pccclr = 0;					
//				}
//			}
			if (g_FClrWarnTimer == 0)
			{//冲洗结束
				g_WIFIFLASH_f.bits.b_flash_first = 0;
				g_WIFIFLASH_f.bits.b_flash_pccclr = 0;
				g_WIFIFLASH_f.bits.b_flash_roclr = 0;
			}
			if (g_Holiday_ClrTimer == 0)
				{//鲜活水冲洗结束
				g_WIFIFLASH_f.bits.b_flash_holyclr = 0;
				g_WIFIFLASH_f.bits.b_flash_nouseclr = 0;
			}
			
			g_WifiFlash_Sta = 0;
			if ((g_State_Work >= C_WorkState_ForceFClrD) && (g_State_Work <= C_WorkState_FClrWarn))
			{
				if (g_WIFIFLASH_f.bits.b_flash_first)
				{
					g_WifiFlash_Sta = CURFLASHTYPE_FIRST;
				}
				else if (g_WIFIFLASH_f.bits.b_flash_pccclr)
				{
					g_WifiFlash_Sta = CURFLASHTYPE_RESTCLR;
				}
				else if (g_WIFIFLASH_f.bits.b_flash_roclr)
				{
					g_WifiFlash_Sta = CURFLASHTYPE_RESTCLR;
				}
			}
			else if (g_State_Work == C_WorkState_HolidayClr)
			{
				if (g_WIFIFLASH_f.bits.b_flash_holyclr)
				{
					g_WifiFlash_Sta = CURFLASHTYPE_HOLYCLR;
				}
				else if (g_WIFIFLASH_f.bits.b_flash_nouseclr)
				{
					g_WifiFlash_Sta = CURFLASHTYPE_NOUSECLR;
				}
			}			
			
//			if (g_WIFIFLASH_f.bits.b_flash_first)
//			{//首次冲洗
//				if (g_State_Work == C_WorkState_ForceFClrD)
//				{//强制冲洗
//					g_WifiFlash_Sta = CURFLASHTYPE_FIRST;
//				}
//				else if (g_State_Work == C_WorkState_FClrWarn)
//				{//膜厚冲洗
//					g_WifiFlash_Sta = CURFLASHTYPE_FIRST;
//				}
//				else if (g_State_Work == C_WorkState_HolidayClr)
//				{
//					if (g_WIFIFLASH_f.bits.b_flash_holyclr)
//					{
//						g_WifiFlash_Sta = CURFLASHTYPE_HOLYCLR;
//					}
//					else if (g_WIFIFLASH_f.bits.b_flash_nouseclr)
//					{
//						g_WifiFlash_Sta = CURFLASHTYPE_NOUSECLR;
//					}
//				}				
//			}
//			else if (g_WIFIFLASH_f.bits.b_flash_pccclr)
//			{//CF复位冲洗
//				if ((g_State_Work >= C_WorkState_ForceFClrD) && (g_State_Work <= C_WorkState_FClrWarn))
//				{
//					g_WifiFlash_Sta = CURFLASHTYPE_RESTCLR;
//				}
//				else if (g_State_Work == C_WorkState_HolidayClr)
//				{
//					if (g_WIFIFLASH_f.bits.b_flash_holyclr)
//					{
//						g_WifiFlash_Sta = CURFLASHTYPE_HOLYCLR;
//					}
//					else if (g_WIFIFLASH_f.bits.b_flash_nouseclr)
//					{
//						g_WifiFlash_Sta = CURFLASHTYPE_NOUSECLR;
//					}
//				}				
//			}
//			else if (g_WIFIFLASH_f.bits.b_flash_roclr)
//			{//RO复位冲洗
//				if ((g_State_Work >= C_WorkState_ForceFClrD) && (g_State_Work <= C_WorkState_FClrWarn))
//				{
//					g_WifiFlash_Sta = CURFLASHTYPE_RESTCLR;
//				}
//				else if (g_State_Work == C_WorkState_HolidayClr)
//				{
//					if (g_WIFIFLASH_f.bits.b_flash_holyclr)
//					{
//						g_WifiFlash_Sta = CURFLASHTYPE_HOLYCLR;
//					}
//					else if (g_WIFIFLASH_f.bits.b_flash_nouseclr)
//					{
//						g_WifiFlash_Sta = CURFLASHTYPE_NOUSECLR;
//					}
//				}				
//			}
//			else if (g_WIFIFLASH_f.bits.b_flash_holyclr)
//			{//鲜活水冲洗
//				if (g_State_Work == C_WorkState_HolidayClr)
//				{
//					g_WifiFlash_Sta = CURFLASHTYPE_HOLYCLR;
//				}
//			}
//			else if (g_WIFIFLASH_f.bits.b_flash_nouseclr)
//			{//简易生活水
//				if (g_State_Work == C_WorkState_HolidayClr)
//				{				
//					g_WifiFlash_Sta = CURFLASHTYPE_NOUSECLR;
//				}
//			}
			
			/*当前状态变化*/
			if (s_State_Work_wifi != g_State_Work){
					s_State_Work_wifi = g_State_Work;
				g_WIFIAPP_f.bits.b_Wifi_SendALL = 1;
//					g_WifiFlag.bits.b_SendCurSta_En = 1;
			}
			/*故障状态改变*/
			if (s_Error_flag_wifi != g_Error_Flag){
				s_Error_flag_wifi = g_Error_Flag;
//				g_WifiFlag.bits.b_SendCurSta_En = 1;
				g_WIFIAPP_f.bits.b_Wifi_SendALL = 1;
			}				
			/*滤芯1复位状态*/
			if (g_WIFIAPP_f.bits.b_WifiF1RST_U)
			{
				g_WIFIAPP_f.bits.b_WifiF1RST_U = 0;
				g_WIFIAPI_f.bits.b_WifiF1RST_U = 1; 
				g_WIFIAPP_f.bits.b_Wifi_SendALL = 1;
			}
			/*滤芯2复位状态*/
			if (g_WIFIAPP_f.bits.b_WifiF2RST_U)
			{
				g_WIFIAPP_f.bits.b_WifiF2RST_U = 0;
				g_WIFIAPI_f.bits.b_WifiF2RST_U = 1;
				g_WIFIAPP_f.bits.b_Wifi_SendALL = 1;
			}
      /*上报全部数据*/
      if(g_WIFIAPP_f.bits.b_Wifi_SendALL)
			{//上报全部数据
				g_WIFIAPP_f.bits.b_Wifi_SendALL = 0;
				g_McuTxCmd_M.bits.b_AllData_up =1;
			}				
		}
		/*发送处理*/
		WIFI_Send_handle();		
		/*接收数据*/
    WIFI_Receive_handle();		 
	 }		 				
}


