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
#include "..\USER_HALL\inc\time_base.h"
#include "..\USER_APP\inc\app_work_statues.h"
#include "..\USER_APP\inc\app_error_deal.h"
#include "..\USER_APP\inc\app_filter_deal.h"
#include "..\USER_APP\Inc\app_key_deal.h"
#include "..\USER_APP\inc\app_ui_display.h"
#include "..\USER_APP\Inc\app_tds_cal.h"
#include "..\USER_HALL\inc\api_hlpress_sw.h"
#include "..\USER_HALL\inc\api_uart_protocol.h"
#include "..\USER_HALL\inc\api_pwmbuzz_drv.h"
#include "..\USER_HALL\inc\api_hlpress_sw.h"
#include "..\USER_HALL\inc\api_flow_deal.h"
#include "..\USER_HALL\inc\jdjz_protocol.h"
#include "..\USER_HALL\inc\api_faucet_protocol.h"
#include "..\USER_HALL\inc\api_faucetbuzzer_drv.h"
/*define----------------------------------------*/
#define UIDIS_TIMEBASE_MS  (100)  //100MS时机 
#define TDSPREDEALTIME     (300)  //30s 
#define C_WIFI_CN_TIME  (1200)  //2min后灭灯

//龙头使用定义
#define  Display_OFF  0x00
#define  Display_ON  0xFF
#define  Display_8  0x7F
#define  Display_E   0x0A
#define  Display_cb  0x0d

#define  StandbyLED_fun_10S  100

bit g_F_500MS = 0;
static xdata   uint8_t  s_Error_Display = 0;
/*龙头数码管*/
static uint8_t code LED_BUF[] = 
{ 0x3f,   //0
	0x06,   //1
	0x5b,   //2
	0x4f,   //3
	0x66,   //4
	0x6d,   //5
	0x7d,   //6
	0x07,   //7
	0x7f,   //8
	0x6f,   //9
	0x79,   //E
  0x40,   //11
	0x00,   //12
	0x40,   //13
};
#define  C_SLEEP_TIME (60*10)  //龙头休眠时间


/*Groble variable-------------------------------*/
xdata uint8_t WIFI_LED_Staus=0;  //WiFi灯状态
xdata uint16_t wifi_off = 0;     //wifi熄灭
xdata uint16_t g_SleepTime = 0;  //睡眠计时

bit g_F_PWOER_3S = 0;            //上电前3s用标志位 按键用，还有4个图标用
bit g_F_Sleep = 0;               //龙头睡眠
/*Private variable------------------------------*/
//static xdata TimeDly_t s_UIDIS_TimeDly;  //显示时基
static xdata uint8_t s_PowerOn_dis = 30; //上电显示3S
static xdata uint8_t s_disflash = 0;     //显示闪烁
static xdata uint16_t s_TDSDis_predeal = 0;//制水状态预处理30S 
//static xdata uint8_t s_wifiledflash = 0; //wifi灯闪烁显示 
//static xdata uint8_t s_WIFI_disflash = 0;     //显示闪烁

static xdata uint8_t s_ERRFlash_time = 0; //故障的闪烁时间
static xdata uint8_t s_ERRDark_time = 0;  //故障闪烁的灭灯时间
static xdata uint8_t s_ERRFlash_cnt = 0;  //故障的闪烁次数

static xdata LED_DISP1_T s_LEDdis_1_buf = {0x00};  //led_1 缓存
static xdata LED_DISP2_T s_LEDdis_2_buf = {0x00};	//led_2 缓存
static xdata TAP_DISP_T s_LEDdis_Tap_buf = {0x00}; //龙头显示缓存

static xdata uint16_t s_Wifi_cnn_time = 0;  //WiFi联网时间计时  

bit s_errdis_r_f = 0;    //显示红灯或黄灯1：红灯，0：黄灯
bit s_errdis_lock_f = 0; //故障显示锁住
/*funtion declare-------------------------------*/
void PowerOndis_fun(void);
void WashDis_fun(void);
void tds_dis_fun(void);
void FilterPP_leddis_fun(void);
void FilterMRO_leddis_fun(void);
//void FilterTAPS_leddis_fun(void);
void error_dis_fun(void);
void Wifi_LEDdis_fun(void);

/*龙头显示函数*/
void FaucetLED_fun(void);
void FaucetLifeLed_fun(void);
void GetWater_LEDfun(void);
void Life_Raw_LEDfun(void);
void TDS_Value_fun(void);
void WaterYield_LED_fun(void);
void Display8_Err_Flicker(void);
//void Display8_Flicker(void);
void Sleep_Mode(void);
void FactoryRest_LED_fun(void);
void Sleep_Mode(void);
void LED_OFF_fun(void);
/**
*@ Description:LED灯显示，时基100ms
* @param req - none
* @param ind - none
* @return none
*/
void LED_Display_mainloop(void)
{
//	if (TimeDly_ms(&s_UIDIS_TimeDly,UIDIS_TIMEBASE_MS) == 1){
//		/*灯全灭*/
		s_disflash++;
		if (s_disflash >= 10){
			s_disflash = 0;
		}
		s_LEDdis_1_buf.byte = 0x00;
		s_LEDdis_2_buf.byte = 0x00;
    s_LEDdis_Tap_buf.byte = 0x00;		
		if (s_PowerOn_dis){
			s_PowerOn_dis--;
			PowerOndis_fun();
      FaucetLED_fun();			
			/*上电冲洗20S要等上电3S显示之后开始执行*/
			if (s_PowerOn_dis == 0){
				g_FilterClrTimer = C_WorkClrTimer_20s;
				g_F_PWOER_3S = 1;
				g_f_3S_stop = 1;
				/*灭灯*/
				g_LED28_FilterYellow = Display_OFF;
				g_LED30_FilterBlue = Display_OFF;	
				g_LED27_FilterRed =Display_OFF;					
				g_LED26_RawWaterTDS = Display_OFF;
				g_LED29_DrinkingWaterTDS = Display_OFF;
				g_LED32_WaterYield  = Display_OFF;
        g_LED22_5L = Display_OFF;
        g_LED23_3L = Display_OFF;
        g_LED24_1_5L = Display_OFF;
        g_LED25_0_5L = Display_OFF;				
			}
			/**/			
		}
		else if (g_KeyType & FACTORYSET_OK)
		{/*恢复出厂设置*/
			if (s_disflash >= 5){
				/*蓝色*/
				s_LEDdis_1_buf.byte |= 0x11;
				s_LEDdis_2_buf.byte |= 0x30;
				s_LEDdis_Tap_buf.bits.b_tapled_b = 1;				
			}
      FactoryRest_LED_fun();			
		}
		else{			
				/*故障显示*/
				if ((g_Error_Flag & cf_Error_Work) || F_WaterOverTime || g_F_RX_Error){
					error_dis_fun();
					Display8_Err_Flicker();
					/*其他的龙头灯熄灭*/
          g_LED22_5L = Display_OFF;			    
					g_LED24_1_5L = Display_OFF;			    
					g_LED23_3L = Display_OFF;			    
					g_LED25_0_5L =Display_OFF;	
					g_LED32_WaterYield  = Display_OFF;

					g_LED34_DrinkingWater  = Display_OFF;
					g_LED35_OutWater = Display_OFF;
					
					g_LED29_DrinkingWaterTDS = Display_OFF;
					g_LED33_WaterLife = Display_OFF;
					g_LED26_RawWaterTDS = Display_OFF;	

					g_LED30_FilterBlue = Display_OFF;
					g_LED28_FilterYellow = Display_OFF;
					g_LED27_FilterRed = Display_OFF;					
//					s_TDSDis_predeal = 0;
//					g_IDLdelay_Time = WATERTOIDLE_TIME;
          /*7字龙头的睡眠时间清零*/
          g_F_Sleep = 0;
			    g_SleepTime = 0;
					/**/
				}
				else{
					/*冲洗*/
					  if ((g_State_Work >= C_WorkState_RstFClrB) && (g_State_Work <= C_WorkState_HolidayClr)){
							/*滤芯显示,冲洗待机不会常亮5min*/
							WashDis_fun();
//							if ((g_State_Work >= C_WorkState_ForceFClrD) && (g_State_Work <= C_WorkState_FClrWarn))
//							{
//								Display8_Flicker();								
//							}
//							if(g_State_Work == C_WorkState_FClrWarn) //膜后冲洗滤芯寿命灯
//							{
//								g_LED30_FilterBlue = Display_ON;	
//							}							
//							g_IDLdelay_Time = 0;
							/*7字龙头的睡眠时间清零*/
							if (g_State_Work != C_WorkState_HolidayClr)
							{
								g_F_Sleep = 0;
								g_SleepTime = 0;	
							}						
							/**/
							if (!g_F_Sleep)
							{
								TDS_Value_fun();								
							}
					   }
						else if (g_State_Work == C_WorkState_Water){
//							tds_dis_fun();
							s_LEDdis_2_buf.bits.b_Led_wat = 1;
//							FilterTAPS_leddis_fun();
							TDS_Value_fun();
							/*7字龙头的睡眠时间清零*/
							g_F_Sleep = 0;
							g_SleepTime = 0;							
						}
						else{
							/*待机*/
							/*待机判断是否灭屏*/
						 TDS_Value_fun();
             if (!g_TapClean_sw)
             {//生活水也没有取水
							 g_LED26_RawWaterTDS = Display_OFF;	 //原水灯亮
							 g_LED29_DrinkingWaterTDS = Display_OFF;	  // 直饮水灭	
               Sleep_Mode();							 
						 }							 
					}
					/*滤芯寿命灯显*/	
					FilterPP_leddis_fun();
					FilterMRO_leddis_fun();
//					if ((g_State_Work >= C_WorkState_ForceFClrD) && (g_State_Work <= C_WorkState_FClrWarn))
//					{
//						if (g_F_500MS)
//						{
//							FaucetLifeLed_fun();
//						}
//						else
//						{
//							g_LED30_FilterBlue = Display_OFF;
//							g_LED28_FilterYellow = Display_OFF;
//							g_LED27_FilterRed = Display_OFF;
//						}
//					}
//					else
//					{
						FaucetLifeLed_fun();						
//					}
					Wifi_LEDdis_fun();
					/*没有故障的时候才能亮*/
					if ((g_F_PWOER_3S) && (!g_F_Sleep))
					{		
						GetWater_LEDfun();
						Life_Raw_LEDfun();
						WaterYield_LED_fun();
					}					
				}
//			}
		}
		g_LEDdis_1.byte = s_LEDdis_1_buf.byte;
		g_LEDdis_2.byte = s_LEDdis_2_buf.byte;
		g_LEDdis_Tap.byte = s_LEDdis_Tap_buf.byte;
		/*LED驱动*/
		LED_Drv_Out_fun();
		/*龙头驱动*/
//		LED_Taps_Drv();
}

/*
*@description:上电显示3S时间，先点亮蓝色1S，再点亮紫色1S
 *            接着点亮红色1S
*@param:none    
*@param:none
*@return:none
};
*/
void PowerOndis_fun(void)
{
	if (s_PowerOn_dis >= 20){
		/*蓝色*/
		s_LEDdis_1_buf.byte |= 0x11;
		s_LEDdis_2_buf.byte |= 0x30;
		s_LEDdis_Tap_buf.bits.b_tapled_b = 1;
	}
	else if (s_PowerOn_dis >= 10){
		/*黄色*/
		s_LEDdis_1_buf.byte |= 0x22;
		s_LEDdis_2_buf.byte |= 0x30;
		s_LEDdis_Tap_buf.bits.b_tapled_g = 1;		
	}
	else{
		/*红色*/
		s_LEDdis_1_buf.byte |= 0x44;
		s_LEDdis_2_buf.byte |= 0x30;
		s_LEDdis_Tap_buf.bits.b_tapled_r = 1;		
	}
	/*故障灯闪烁*/
	if (s_PowerOn_dis >= 15)
	{//黄灯
		s_LEDdis_2_buf.bits.b_Led_erg = 1;
	}
	else
	{//红灯
		s_LEDdis_2_buf.bits.b_Led_err = 1;
	}
}


/*
*@description:故障时灯显示
*@param:none    
*@param:none
*@return:none
};
*/
void error_dis_fun(void)
{
	if (g_Error_Flag & cf_Error3){
		/*漏水故障*/
		if (!s_errdis_lock_f)
		{
			s_errdis_lock_f = 1;
			s_ERRFlash_cnt = 1;
      s_errdis_r_f = 1;
      s_Error_Display	= 2;			
		}
	}
	else if ((g_Error_Flag & cf_Error1) || F_WaterOverTime){
		/*泵超时*/
		if (!s_errdis_lock_f)
		{
			s_errdis_lock_f = 1;
			s_ERRFlash_cnt = 2;
      s_errdis_r_f = 1;
      s_Error_Display	= 3;			
		}
	}
	else if (g_Error_Flag & cf_Error2){
		/*泵频繁启停*/
		if (!s_errdis_lock_f)
		{
			s_errdis_lock_f = 1;
			s_ERRFlash_cnt = 3;
      s_errdis_r_f = 1;
      s_Error_Display	= 4;			
		}
	}		
	else if (g_Error_Flag & cf_Error6){
		/*低温故障报警*/
		if (!s_errdis_lock_f)
		{
			s_errdis_lock_f = 1;
			s_ERRFlash_cnt = 1;
      s_errdis_r_f = 0;	
      s_Error_Display	= 5;			
		}		
	}
	else if (g_F_RX_Error)
	{//与龙头通讯故障
		if (!s_errdis_lock_f)
		{
			s_errdis_lock_f = 1;
			s_ERRFlash_cnt = 2;
			s_errdis_r_f = 0;	
			s_Error_Display	= 9;
		}			
	}
	
  /*闪烁*/
  if (s_ERRFlash_cnt)
	{//闪烁次数
		s_ERRDark_time++;
		if (s_ERRDark_time >= 20)
		{//灭0.5S时间
			s_ERRDark_time = 20;
			s_ERRFlash_time++;
			if (s_ERRFlash_time >= 20)
			{
				s_ERRFlash_time = 0;
				s_ERRFlash_cnt--;
			}
			else if (s_ERRFlash_time <= 10)
			{
				if (s_errdis_r_f)
				{//闪红灯
					s_LEDdis_2_buf.bits.b_Led_err = 1;
				}
				else
				{//黄灯闪
					s_LEDdis_2_buf.bits.b_Led_erg = 1;
				}
			}
		}
	}
  else
	{
		s_ERRDark_time = 0;
		s_errdis_lock_f = 0;
		s_errdis_r_f = 0;
	}		
  	
}

/*
*@description:冲洗过程中数码管灯显示瀑布水
*@param:none    
*@param:none
*@return:none
};
*/
void WashDis_fun(void)
{
	if (s_disflash >= 5){
		s_LEDdis_2_buf.bits.b_Led_wat = 1;
    if (g_State_Work == C_WorkState_ForceFClrD){
			/*膜前冲洗5分钟*/
//			s_LEDdis_Tap_buf.bits.b_tapled_r = 1;
			s_LEDdis_Tap_buf.bits.b_tapled_b = 1;
		}
		else if ((g_State_Work == C_WorkState_RstFClrB) || (g_State_Work == C_WorkState_HolidayClr)){
			/*膜前冲洗20S,假日阀冲洗*/
//			tds_dis_fun(g_tds_laststatue);	
		}
    else if (g_State_Work == C_WorkState_FClrWarn){
//			tds_dis_fun(g_tds_statue);
//			g_tds_laststatue = g_tds_statue;
			s_LEDdis_Tap_buf.bits.b_tapled_b = 1;
		}    			
	}	
}

/*
*@description:制水状态下显示
*@param:none    
*@param:none
*@return:none
};
*/
//void tds_dis_fun(void)
//{

//}

/*
*@description:根据tds值水质情况亮灯
*@param:tds_statue_temp:tds值的水质状态    
*@param:none
*@return:none
};
*/
//void tds_dis_fun(uint8_t tds_statue_temp)
//{
//	switch(tds_statue_temp){
//		case WATERQUALITY_BAD:
//			g_LEDdis.bits.TDSDis_red = 1;
//			break;
//		case WATERQUALITY_GOOD:
//			g_LEDdis.bits.TDSDis_red = 1;
//			g_LEDdis.bits.TDSDis_blue = 1;	
//			break;
//		case WATERQUALITY_EXCELLENT:
//			g_LEDdis.bits.TDSDis_blue = 1;
//			break;
//		default:
//			break;
//	}
//}
/*
*@description:PP滤芯寿命灯
*@param:none  
*@param:none
*@return:none
};
*/
void FilterPP_leddis_fun(void)
{
	/*滤芯PP*/
	switch(g_F1.state){
		case C_FilterState_0:
		s_LEDdis_1_buf.bits.b_Led_cfb = 1;
		break;
		case C_FilterState_1:	
		s_LEDdis_1_buf.bits.b_Led_cfg = 1;	
		break;
		case C_FilterState_2:
		s_LEDdis_1_buf.bits.b_Led_cfr = 1;	
		break;
		default:
			break;
	}
}
/*
*@description:MRO滤芯寿命灯
*@param:none  
*@param:none
*@return:none
};
*/
void FilterMRO_leddis_fun(void)
{
	/*MRO*/
	switch(g_F2.state){
		case C_FilterState_0:
		s_LEDdis_1_buf.bits.b_Led_rob = 1;			
		break;
		case C_FilterState_1:
		s_LEDdis_1_buf.bits.b_Led_rog = 1;	
		break;
		case C_FilterState_2:
		s_LEDdis_1_buf.bits.b_led_ror = 1;		
		break;
		default:
			break;
	}	
}
/*
*@description:7字龙头灯显示
*@param:none  
*@param:none
*@return:none
};
*/
void FaucetLifeLed_fun(void)
{//
	if ((g_F1.state >= C_FilterState_2) || (g_F2.state >= C_FilterState_2)){
		/*到期*/
	  if(!g_F_Sleep)     //膜前冲洗都不能亮
		 {
				g_LED27_FilterRed =Display_ON;
		    g_LED30_FilterBlue = Display_OFF;	
		    g_LED28_FilterYellow = Display_OFF;
		 }
	}
	else if((g_F1.state >= C_FilterState_1) || (g_F2.state >= C_FilterState_1)){
		/*预警*/
		if(!g_F_Sleep)     //膜前冲洗都不能亮
		{
			 g_LED28_FilterYellow = Display_ON;
			 g_LED30_FilterBlue = Display_OFF;	
			 g_LED27_FilterRed =Display_OFF;						 
		}	
	}
	else{
		/*正常*/
  	if(!g_F_Sleep)     //膜前冲洗都不能亮
	  {
		 g_LED30_FilterBlue = Display_ON;
     g_LED28_FilterYellow = Display_OFF;
		 g_LED27_FilterRed =Display_OFF;		 
	  }	
	}	
}

///*
//*@description:龙头灯显示
//*@param:none  
//*@param:none
//*@return:none
//};
//*/
//void FilterTAPS_leddis_fun(void)
//{
//	if ((g_F1.state >= C_FilterState_2) || (g_F2.state >= C_FilterState_2)){
//		/*到期*/
//		s_LEDdis_Tap_buf.bits.b_tapled_r = 1;
//	}
//	else if((g_F1.state >= C_FilterState_1) || (g_F2.state >= C_FilterState_1)){
//		/*预警*/
//		s_LEDdis_Tap_buf.bits.b_tapled_g = 1;
//	}
//	else{
//		/*正常*/
//		s_LEDdis_Tap_buf.bits.b_tapled_b = 1;
//	}
//}

/*
*@description:WiFi指示灯显示
*@param:none  
*@param:none
*@return:none
};
*/
void Wifi_LEDdis_fun(void)
{
//	if (g_Wifi_CNNSta >= WIFICNN_SUC)
//	{//联网成功
//		g_LEDdis_2.bits.b_Led_wifi = 1;
//	}
//	else if (g_Wifi_CNNSta == WIFICNN_CONN)
//	{//联网中
//		if (s_disflash >= 5)
//		{//蓝色闪烁
//			g_LEDdis_2.bits.b_Led_wifi = 1;
//		}		
//	}
//	else if (g_Wifi_CNNSta == WIFICNN_FAIL)
//	{//联网失败
//		if (s_disflash >= 5)
//		{//紫色闪烁
//			g_LEDdis_2.bits.b_Led_wifi = 1;
//		}		
//	}
//	else 
//	{//没有联网
//		g_LEDdis_2.bits.b_Led_wifi = 1;	
//	}
		switch (g_Wifi_CNNSta)
		{
			case WIFI_DIS_OKCN:
			{
				s_LEDdis_2_buf.bits.b_Led_wifi = 1;
				wifi_off = 0;
			}break;
			case WIFI_DIS_OFF:
			{
					s_LEDdis_2_buf.bits.b_Led_wifi = 0;
					wifi_off = 0;
			}break;
			case WIFI_DIS_INCN:
			{
				if (s_disflash >= 5)
				{//蓝色闪烁
					s_LEDdis_2_buf.bits.b_Led_wifi = 1;
				}	
				wifi_off++;
				if(wifi_off>=1200)
				{
					wifi_off = 0;
					g_Wifi_CNNSta = WIFI_DIS_OFF;
				}
			}break;
			default :
			break;
		}
}

/*
*@description:FaucetLED_fun 
*龙头上电显示代码
*@param:none  
*@param:none
*@return:none
};
*/
//龙头显示


//上电前3S
void FaucetLED_fun(void)
{
	g_LED1_Display  =Display_8;//
	g_LED2_Display  =	Display_8;	
	g_LED3_Display  =	Display_8;
	g_LED32_WaterYield  = Display_ON;	
	g_LED33_WaterLife = Display_ON;
	g_LED34_DrinkingWater  = Display_ON;
	g_LED35_OutWater = Display_ON;
  g_LED22_5L = Display_ON;
  g_LED23_3L = Display_ON;
  g_LED24_1_5L = Display_ON;
  g_LED25_0_5L = Display_ON;
	if (s_PowerOn_dis >= 20)  //1s
	{
		/*蓝色*/
		g_LED30_FilterBlue = Display_ON;
		g_LED26_RawWaterTDS = Display_ON;
		g_LED29_DrinkingWaterTDS = Display_ON; 			
	}
	else if (s_PowerOn_dis >= 10)  //2s
	{
		/*黄色*/
			g_LED28_FilterYellow = Display_ON;
			g_LED30_FilterBlue = Display_OFF;	
		  
	 }
	else                           //3s
	{
		/*红色*/
			g_LED27_FilterRed =Display_ON;
      g_LED28_FilterYellow = Display_OFF;		
	}
}

/*
*@description:FaucetLED_fun 
*取水图标
*@param:none  
*@param:none
*@return:none
};
*/
void GetWater_LEDfun(void)
{
	 if(g_TapPur_sw || g_TapClean_sw)
	 {
			g_LED35_OutWater = Display_ON;			
	 }
	 else
	 {	 
	   g_LED35_OutWater = Display_OFF;	
	 }
}

/*
*@description:FaucetLED_fun 
*原水 ，生活水图标
*@param:none  
*@param:none
*@return:none
};
*/
//
void Life_Raw_LEDfun(void)
{
	//根据记忆上次出水模式
	if(g_LifeWater == 1)           //生活水
	{	
	  g_LED34_DrinkingWater  = Display_OFF;
		g_LED33_WaterLife = Display_ON;
//		g_LED29_DrinkingWaterTDS = Display_OFF;
//		if(g_State_Work == C_WorkState_FClrWarn)
//		{		
//			g_LED26_RawWaterTDS = Display_OFF;
//		}
//		else
//		{
//			g_LED26_RawWaterTDS = Display_ON;
//		}				
	}
	else if(g_LifeWater == 2)     //直饮水
	{		 
		g_LED34_DrinkingWater  = Display_ON;
		g_LED33_WaterLife = Display_OFF;
//		g_LED26_RawWaterTDS = Display_OFF;		
	}
	else //待机显示
	{
//			g_LED34_DrinkingWater       = Display_ON;
			g_LED34_DrinkingWater       = Display_OFF;
//		  g_LED29_DrinkingWaterTDS    = Display_OFF;
		  g_LED33_WaterLife           = Display_OFF;
//		  g_LED26_RawWaterTDS         = Display_OFF;
	}	

}

/*
*@description:FaucetLED_fun 
*TDS
*@param:none  
*@param:none
*@return:none
};
*/

void TDS_Value_fun(void)
{
	 uint16_t TDSOUT_Temp,TDSIN_Temp = 500;

	 TDSIN_Temp = g_TdsIn_Dis;
	 if (TDSIN_Temp >= 999)
	 {
		 TDSIN_Temp = 999;
	 }
	 TDSOUT_Temp = g_TdsOut_Dis;
   if (TDSOUT_Temp >= 999)
	 {
		 TDSOUT_Temp = 999;
	 }		 
	 g_LED29_DrinkingWaterTDS = Display_OFF;
   g_LED26_RawWaterTDS = Display_OFF;	
   if((g_State_Work == C_WorkState_Water) || (g_State_Work == C_WorkState_FClrWarn))	
	 {
    if (g_TdsIn_dis_f)
		{
			g_LED1_Display = LED_BUF[TDSIN_Temp/100];
			g_LED2_Display = LED_BUF[TDSIN_Temp/10%10];
			g_LED3_Display = LED_BUF[TDSIN_Temp%10];
			g_LED26_RawWaterTDS = Display_ON;				
		}
    else
		{
			g_LED1_Display = LED_BUF[TDSOUT_Temp/100];
			g_LED2_Display = LED_BUF[TDSOUT_Temp/10%10];
			g_LED3_Display = LED_BUF[TDSOUT_Temp%10]; 
			g_LED29_DrinkingWaterTDS = Display_ON;			
		}			
	 }
	 else
	 {
			g_LED1_Display = LED_BUF[Display_cb];
			g_LED2_Display = LED_BUF[Display_cb];
			g_LED3_Display = LED_BUF[Display_cb];	
	 }		
}

/*
*@description:FaucetLED_fun 
*出水量逻辑
*@param:none  
*@param:none
*@return:none
};
*/
void WaterYield_LED_fun(void)
{
	    uint8_t temp = 0;
     	temp = g_WaterYield_KEY_Cnt;
//		if((!g_Force_ClrTimer) && (!g_FClrWarnTimer)) //膜后时间为0才能显示
//		{
       switch(temp)	
				{
				 case C_WaterYield_ALL:
					 	g_LED32_WaterYield  = Display_OFF;
						g_LED25_0_5L = Display_OFF;	
						g_LED24_1_5L = Display_OFF;			    // 1.5L 图标
						g_LED23_3L = Display_OFF;			    // 3L 图标
						g_LED22_5L = Display_OFF;			    // 5L 图标            				 
					 break;
				   case C_WaterYield_05L:							
						g_LED32_WaterYield  = Display_ON;	
						g_LED25_0_5L = Display_ON;	
						g_LED24_1_5L = Display_OFF;			    // 1.5L 图标
						g_LED23_3L = Display_OFF;			    // 3L 图标
						g_LED22_5L = Display_OFF;			    // 5L 图标
//						if((F_PurOut_CapOK) ||(F_ClenOut_CapOk)) //如果出水量达到熄灭
//						{
//								g_LED25_0_5L = Display_OFF;	
//						    g_LED32_WaterYield  = Display_OFF;
//						}											  
						break;
					
					  case C_WaterYield_1_5L:
						 g_LED32_WaterYield  = Display_ON;
						 g_LED24_1_5L = Display_ON;			    
						 g_LED22_5L = Display_OFF;			    
						 g_LED25_0_5L =Display_OFF;	
						 g_LED23_3L = Display_OFF;							
//						 if((F_PurOut_CapOK) ||(F_ClenOut_CapOk)) //如果出水量达到熄灭
//						 {
//								g_LED24_1_5L = Display_OFF;
//								g_LED32_WaterYield  = Display_OFF;							 
//						 }						
		
						  break;
					 
					 	case C_WaterYield_3L:
						 g_LED32_WaterYield  = Display_ON;	
						 g_LED23_3L = Display_ON;			    
						 g_LED24_1_5L = Display_OFF;			    
						 g_LED22_5L = Display_OFF;			   
						 g_LED25_0_5L =Display_OFF;	
//						 if((F_PurOut_CapOK) ||(F_ClenOut_CapOk)) //如果出水量达到熄灭
//						 {
//							  g_LED23_3L = Display_OFF;	
//								g_LED32_WaterYield  = Display_OFF;							 
//						 }											
											
						  break;
						
						case C_WaterYield_5L:
						g_LED22_5L = Display_ON;			    
				    g_LED24_1_5L = Display_OFF;			    
				    g_LED23_3L = Display_OFF;			    
					  g_LED25_0_5L =Display_OFF;	
										
//					 	if((F_PurOut_CapOK) ||(F_ClenOut_CapOk)) //如果出水量达到熄灭
//						{
//							g_LED22_5L = Display_OFF;
//							g_LED32_WaterYield  = Display_OFF;						
//						}						
						  break;
						default:
							break;
						
				}
//		}
//	  else if(g_State_Work == C_WorkState_FClrWarn)  //在膜后冲洗中
//		{
//					g_LED22_5L = Display_OFF;			    
//				  g_LED24_1_5L = Display_OFF;			    
//				  g_LED23_3L = Display_OFF;			    
//					g_LED25_0_5L =Display_OFF;	
//	        g_LED32_WaterYield  = Display_OFF;			
//		}
	
}
///********************************
//*函数  名：void Time_Cnt()
//*功    能：500ms 计时
//*输入参数：无
//*输出参数：无
//*返 回 值：无
////*********************************/
void Time_500ms_Cnt(void)
{
	static uint8_t time_50ms = 0;
	static uint8_t time_500ms = 0;
	if(++time_50ms >= 5)
	{
		time_50ms = 0;
		 g_F_TX1_EN = 1;
		
   if(++time_500ms >= 10)
	 {
		time_500ms = 0;
		 g_F_500MS =~g_F_500MS;	 
	 }
 }
}	

/*
*@description:FaucetLED_fun 
*数码管500ms闪烁，正常显示计时，错误显示故障代码
*@param:none  
*@param:none
*@return:none
};
*/
void Display8_Err_Flicker(void)
{
	uint8_t  Error_E_Temp = Display_E;  //显示E
	uint8_t  Error_Value_Temp = s_Error_Display;  //显示2 
	if(g_F_500MS)
	{//闪烁
		g_LED1_Display = Display_OFF;
		g_LED2_Display = LED_BUF[Error_E_Temp];
		g_LED3_Display = LED_BUF[Error_Value_Temp]; 		
	}
 else
	{
		g_LED1_Display = Display_OFF;
		g_LED2_Display =  Display_OFF;
		g_LED3_Display =  Display_OFF; 	 	  
	}  	
}

/*
*@description:FaucetLED_fun 
*数码管500ms闪烁，正常显示计时，错误显示故障代码
*@param:none  
*@param:none
*@return:none
};
*/
//void Display8_Flicker(void)
//{
//    
//	  uint16_t Temp = 0;	 
//	  Temp = (g_FClrWarnTimer+g_Force_ClrTimer)/60;  // 冲洗分钟计算
//	  if ((g_FClrWarnTimer+g_Force_ClrTimer) % 60)
//		{//
//			Temp += 1;
//		}
//		/*闪烁*/
//		if(g_F_500MS)
//		{
//			g_LED1_Display = LED_BUF[Temp/100];
//			g_LED2_Display = LED_BUF[Temp/10%10];
//			g_LED3_Display = LED_BUF[Temp%10]; 		
//		}
//	  else
//		{
//			g_LED1_Display = Display_OFF;
//			g_LED2_Display =  Display_OFF;
//			g_LED3_Display =  Display_OFF; 	 	  
//		}
//}

/*
*@description:FaucetLED_fun 
*恢复出厂设置龙头LED全部闪烁
*@param:none  
*@param:none
*@return:none
};
*/
void FactoryRest_LED_fun(void)
{
	if(g_F_500MS)
	{
			g_LED1_Display =  Display_ON;
			g_LED2_Display =  Display_ON;
			g_LED3_Display =  Display_ON; 

			g_LED22_5L = Display_ON;			    
			g_LED24_1_5L = Display_ON;			    
			g_LED23_3L = Display_ON;			    
			g_LED25_0_5L = Display_ON;	
			g_LED32_WaterYield  = Display_ON;

			g_LED34_DrinkingWater  = Display_ON;
			g_LED34_DrinkingWater = Display_ON;
		  g_LED29_DrinkingWaterTDS = Display_ON;
		  g_LED33_WaterLife = Display_ON;
		  g_LED26_RawWaterTDS = Display_ON;	

		 g_LED30_FilterBlue = Display_ON;
		 g_LED28_FilterYellow = Display_ON;
		 g_LED27_FilterRed = Display_ON;
		 g_LED35_OutWater = Display_ON;
	}
	else
	{
			g_LED1_Display =  Display_OFF;
			g_LED2_Display =  Display_OFF;
			g_LED3_Display =  Display_OFF; 

			g_LED22_5L = Display_OFF;			    
			g_LED24_1_5L = Display_OFF;			    
			g_LED23_3L = Display_OFF;			    
			g_LED25_0_5L =Display_OFF;	
			g_LED32_WaterYield  = Display_OFF;

			g_LED34_DrinkingWater  = Display_OFF;
			g_LED34_DrinkingWater = Display_OFF;
		  g_LED29_DrinkingWaterTDS = Display_OFF;
		  g_LED33_WaterLife = Display_OFF;
		  g_LED26_RawWaterTDS = Display_OFF;	

		 g_LED30_FilterBlue = Display_OFF;
		 g_LED28_FilterYellow = Display_OFF;
		 g_LED27_FilterRed = Display_OFF;
		
		 g_LED35_OutWater = Display_OFF;
	}

}



/*
*@description:FaucetLED_fun 
*睡眠模式下关灯
*@param:none  
*@param:none
*@return:none
};
*/

void Sleep_Mode(void)
{
	if(++g_SleepTime >= C_SLEEP_TIME)
	{
		g_SleepTime = C_SLEEP_TIME;
		g_F_Sleep = 1;
		
		LED_OFF_fun();
	}
	
}

/*
*@description:FaucetLED_fun 
*所有灯关闭
*@param:none  
*@param:none
*@return:none
};
*/
void LED_OFF_fun(void)
{

		g_LED1_Display =  Display_OFF;
		g_LED2_Display =  Display_OFF;
		g_LED3_Display =  Display_OFF; 

		g_LED22_5L = Display_OFF;			    
		g_LED24_1_5L = Display_OFF;			    
		g_LED23_3L = Display_OFF;			    
		g_LED25_0_5L =Display_OFF;	
		g_LED32_WaterYield  = Display_OFF;

		g_LED34_DrinkingWater  = Display_OFF;
		g_LED35_OutWater = Display_OFF;
		
		g_LED29_DrinkingWaterTDS = Display_OFF;
		g_LED33_WaterLife = Display_OFF;
		g_LED26_RawWaterTDS = Display_OFF;	

		g_LED30_FilterBlue = Display_OFF;
		g_LED28_FilterYellow = Display_OFF;
		g_LED27_FilterRed = Display_OFF;

}
