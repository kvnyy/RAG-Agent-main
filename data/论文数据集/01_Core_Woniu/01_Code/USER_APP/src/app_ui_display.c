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
#include "api_pwmbuzz_drv.h"
#include "app_work_statues.h"
#include "app_error_deal.h"
#include "app_ui_display.h"
#include "app_key_deal.h"
#include "app_filter_deal.h"
#include "api_canane_wifi_protocol.h"
#include "api_hlpress_sw.h"
#include "api_mix_io.h"
/*define----------------------------------------*/
#define UIDIS_TIMEBASE_MS  (100)  //100MS时机 

#define C_TAPDIS_INV      (50)    //显示间隔时间
#define C_TAPFLSH_TIME    (30)    //闪烁时间

#define C_PWONDIS_TIME    (30)    //上电显示时间,3S
/*globle----------------------------------------*/
uint16_t g_IDLdelay_Time = 0;     //待机时间

/*Private variable------------------------------*/
//static xdata TimeDly_t s_UIDIS_TimeDly;  //显示时基
static uint8_t s_PowerOn_dis = C_PWONDIS_TIME; //上电显示3S
static uint8_t s_disflash = 0;       //显示闪烁
static uint8_t s_wfled_disflash = 0; //WIFIled指示灯闪烁计时
static uint8_t s_tapled_discnt = 0;  //龙头灯显示时间
static uint8_t s_tapled_flash = 0;   //龙头灯闪烁计时
//static xdata uint8_t s_RestFlash_time = 0; //复位时的闪烁时间
//static xdata uint8_t s_RestFlash_cnt = 0;  //复位的闪烁次数
//static xdata uint8_t s_RestDark_time = 0;  //闪烁的灭灯时间
static uint8_t s_4ginfactorymode_discnt = 0; //4G模块处于厂测模式下的灯显情况
//static xdata uint16_t s_DisCal16u_buf1,s_DisCal16u_buf2;
//static xdata uint8_t s_DisCal8u_buf1,s_DisCal8u_buf2,s_DisCal8u_buf3;

static LEDdis_T s_Leddis_buf = {0x00};   //板子上灯显示缓存
static uint8_t s_Tapdisctl_buf = C_TAP_DISOFF; //龙头显示缓存

/*测试的变量*/
//static xdata uint8_t s_FactoryTest_time = 0;
//static xdata uint8_t s_FactoryTest_num = 0;
//static xdata uint8_t s_FactoryTest_valve = 0;
/*funtion declare-------------------------------*/
void PowerOndis_fun(void);
void Wat_leddis_fun(void);
//void Err_leddis_fun(void);
void pwon_wifi_leddis_fun(void);
void wifi_leddis_fun(void);
void Filter_ledDis_fun(void);
void Tap_leddis_fun(void);
void FilterPP_leddis_fun(void);
void FilterMRO_leddis_fun(void);
void Factory_leddis_fun(void);
void Wifi_4Ginfactorymode_dis_fun(void);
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
	if (s_disflash >= 10)
	{
		s_disflash = 0;
		g_allother_usr_flag.bits.g_f_ledflashslow = ~g_allother_usr_flag.bits.g_f_ledflashslow;
	}

	s_wfled_disflash++;	//4秒
	if (s_wfled_disflash >= 40)
	{
		s_wfled_disflash = 0;
	}

    s_Leddis_buf.ledbyte = 	0x00;
    s_Tapdisctl_buf = C_TAP_DISOFF;
	// WIFI模块取消联网成功判断，允许开机
    // if ((!g_wifi_usr_falg.bits.b_wfcnn_ok) && (!g_allother_usr_flag.bits.g_f_wifinocnn_work))	
	// {//没有联网成功，不允许开机
	// 	pwon_wifi_leddis_fun();
	// }			
	// else 
	if (s_PowerOn_dis)
	{
		if (s_PowerOn_dis == C_PWONDIS_TIME) 
		{
			BuzzConfig_fun(30,1,1);  //上电鸣叫一声，3S
		}
		s_PowerOn_dis--;
		PowerOndis_fun();
		if(s_PowerOn_dis == 0)
		{//显示3S,之后开机
			g_work_usr_flag.bits.g_f_pw_startwork = 1;
		}
	}
	else if (g_work_usr_flag.bits.g_f_factory_en)
	{//厂测显示
		Factory_leddis_fun();
	}
	else if (g_wifi_usr_extfalg.bits.b_wf_infactorymode)
	{//wifi模组处于产测模式下
		Wifi_4Ginfactorymode_dis_fun();
	}
	else
	{			
		Wat_leddis_fun();  //制水灯
		Filter_ledDis_fun();
		wifi_leddis_fun();
//			Err_leddis_fun();
		Tap_leddis_fun();
	}
	g_LEDdis_1.ledbyte = s_Leddis_buf.ledbyte;
	g_tap_disctl = s_Tapdisctl_buf;
	/*LED驱动*/
	LED_Drv_Out_fun();
	/*龙头显示驱动*/
	TAP_Dis_drv_fun();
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
		s_Leddis_buf.ledbyte = 0x55;
	}
	else if (s_PowerOn_dis >= 10){
		/*红色*/
		s_Leddis_buf.ledbyte = 0xAA;
	}
	else{
		/*蓝色*/
		s_Leddis_buf.ledbyte = 0x55;
	}
}


/*
*@description:制水灯显示
*@param:none    
*@param:none
*@return:none
};
*/
void Wat_leddis_fun(void)
{
	if (g_Error_Flag & cf_Error_Work)
	{ /*故障蓝灯常亮*/
		if (g_Error_Flag & cf_Error3) 		// 漏水指示灯
		{//漏水优先显示
			s_Leddis_buf.ledbits.b_Led_watr = 1; // 漏水故障：制水灯红色常亮			
		}
		else if(g_Error_Flag & cf_Error8)	// 缺水故障灯
		{
			if (s_disflash >= 5)
			{//
		     	s_Leddis_buf.ledbits.b_Led_watb = 1; // 缺水故障：制水灯蓝色闪烁 0.5s频率
			}
		}			
		else if (g_Error_Flag & cf_Error1)	// 超时故障灯
		{// 超时故障
			if (s_disflash >= 5)
			{// 超时故障：制水灯红色闪烁 0.5s频率
				s_Leddis_buf.ledbits.b_Led_watr = 1;
			}
		}
		else if (g_Error_Flag & cf_Error4)
		{//串货
			if (g_allother_usr_flag.bits.g_f_ledflashslow)
			{
				s_Leddis_buf.ledbits.b_Led_watr = 1;
			}
		}
		else 
		{//没有信号交互，拔掉模组
			if (g_allother_usr_flag.bits.g_f_ledflashslow)
			{
				s_Leddis_buf.ledbits.b_Led_watb = 1;
			}				
		}		
	}
	else if ((g_State_Work >= C_WorkState_RstFClrB) && (g_State_Work <= C_WorkState_HolidayClr))
	{/*冲洗蓝色常亮*/
		s_Leddis_buf.ledbits.b_Led_watb = 1;
	}
	else if(g_State_Work == C_WorkState_Water)
	{/*制水闪烁*/
		if (s_disflash >= 5) // 制水灯蓝色闪烁 0.5s频率
		{
			s_Leddis_buf.ledbits.b_Led_watb = 1;
		}
	}
	else
	{/*待机*/
		if (g_IDLdelay_Time)
		{
			// 电控书写的是4G灯
			s_Leddis_buf.ledbits.b_Led_watb = 1;			
		}			
	}
}

/*
*@description:wifi指示灯上电联网时的显示
*@param:none    
*@param:none
*@return:none
*/
void pwon_wifi_leddis_fun(void)
{//
	if (g_wifi_cnnfail_t < WIFI_CNNFAIL_TIME)
	{//5min内4G灯闪烁
		if (g_wifi_usr_falg.bits.b_wfcnn_ok)
		{//联网成功
			s_Leddis_buf.ledbits.b_led_errb = 1;
		}
		else
		{
			if (s_disflash >= 5)
			{
				s_Leddis_buf.ledbits.b_led_errb = 1;
			}		
		}		
	}	
}

/// @brief wifi 4G模组处于产测模式下的显示, 制水灯，3IN1灯，RO灯，联网灯
/// 依次蓝色点亮，每个灯的点亮时间是0.2S.此时的机器功能正常使用。
/// @param none
/// @return none
void Wifi_4Ginfactorymode_dis_fun(void)
{
	s_4ginfactorymode_discnt++;
	if (s_4ginfactorymode_discnt > 8)
	{
		s_4ginfactorymode_discnt = 0;
	}
	/*依次点亮灯*/
	if (s_4ginfactorymode_discnt <= 2)
	{
		s_Leddis_buf.ledbits.b_Led_watb = 1;
	}
	else if (s_4ginfactorymode_discnt <= 4)
	{
		s_Leddis_buf.ledbits.b_Led_cfb = 1;
	}
	else if (s_4ginfactorymode_discnt <= 6)
	{
		s_Leddis_buf.ledbits.b_Led_rob = 1;
	}
	else if (s_4ginfactorymode_discnt <= 8)
	{
		s_Leddis_buf.ledbits.b_led_errb = 1;
	}
}

/*
*@description:wifi指示灯
*@param:none    
*@param:none
*@return:none
*/
void wifi_leddis_fun(void)
{
	// if (g_Error_Flag & cf_Error_Work) /* 故障蓝灯常亮 */
	// { 
	// 	if (g_Error_Flag & cf_Error4) 		// 串货
	// 	{
	// 		s_Leddis_buf.ledbits.b_led_errb = 0;
	// 	}
	// 	else if (g_Error_Flag & cf_Error5)  // 无网络
	// 	{
	// 		s_Leddis_buf.ledbits.b_led_errb = 0;
	// 	}
	// 	else //其他故障
	// 	{
	// 		// 现在这个灯只根据wifi状态进行闪烁
	// 		//s_Leddis_buf.ledbits.b_led_errb = 1;
	// 	}		
	// }		
	// else
	{
		if (g_wifi_usr_falg.bits.b_wfcnn_ok) // 联网成功
		{
			s_Leddis_buf.ledbits.b_led_errb = 1;
		}
		else // 未联网的时候， 4S闪烁一次
		{	
			if (s_wfled_disflash >= 35)
			{
				s_Leddis_buf.ledbits.b_led_errb = 1;
			}
		}
	}
}
/*
*@description:故障灯
*@param:none    
*@param:none
*@return:none
};
*/
//void Err_leddis_fun(void)
//{
//	if (g_Error_Flag & cf_Error_Work)
//	{
//		if (g_Error_Flag & cf_Error3)
//		{/*漏水故障*/
//			s_Leddis_buf.ledbits.b_led_errr = 1;
//		}
//		else if(g_Error_Flag & cf_Error8)
//	  {
//		  if (s_disflash >= 5)
//		  {//
//		     	s_Leddis_buf.ledbits.b_led_errb = 1;
//			}		
//		}
//		else
//		{/*超时故障*/
//			s_Leddis_buf.ledbits.b_led_errb = 1;			
//		}		
//	}
//	else if ((g_State_Work >= C_WorkState_Water) && (g_State_Work <= C_WorkState_HolidayClr))
//	{//工作中
//		s_Leddis_buf.ledbits.b_led_errb = 1;
//	}
//	else
//	{//待机
//		if (g_IDLdelay_Time)
//		{
//			s_Leddis_buf.ledbits.b_led_errb = 1;
//		}
//	}
//}

/*
*@description:滤芯指示灯显示
*@param:none    
*@param:none
*@return:none
### 4.2 状态指示规则对照
剩余寿命  |	  CF滤芯LED  |  RO滤芯LED |	   蜂鸣器 
0%<F≤10% |   蓝色闪烁 	 |	蓝色闪烁  |	   无
到期 	  |	  红色常亮   |  红色常亮  |    无 
≥10% 	 |   蓝色常亮    | 	蓝色常亮  |    无
*/
void Filter_ledDis_fun(void)
{
	if (g_Error_Flag & cf_Error_Work)
	{//故障显示
		if(g_Error_Flag & cf_Error3)
		{/*漏水故障*/
//      s_Leddis_buf.ledbits.b_Led_cfb = 1;
//      s_Leddis_buf.ledbits.b_Led_rob = 1;	
			FilterPP_leddis_fun();
			FilterMRO_leddis_fun();			
		}
		else if(g_Error_Flag & cf_Error8)
	  	{
			if (s_disflash >= 5)
			{//
				s_Leddis_buf.ledbits.b_Led_cfb = 1;
				s_Leddis_buf.ledbits.b_Led_rob = 1;
			}			
		}
		else if (g_Error_Flag & cf_Error1)
		{//超时报警
			s_Leddis_buf.ledbits.b_Led_cfb = 1;
			s_Leddis_buf.ledbits.b_Led_rob = 1;
//			FilterPP_leddis_fun();
//			FilterMRO_leddis_fun();			
		}
		else if (g_Error_Flag & cf_Error4)
		{//串货
			if (g_allother_usr_flag.bits.g_f_ledflashslow)
			{
				s_Leddis_buf.ledbits.b_Led_cfr = 1;
				s_Leddis_buf.ledbits.b_Led_ror = 1;
			}
		}
		else 
		{//没有信号交互，拔掉模组
			if (g_allother_usr_flag.bits.g_f_ledflashslow)
			{
				s_Leddis_buf.ledbits.b_Led_cfb = 1;
				s_Leddis_buf.ledbits.b_Led_rob = 1;				
			}				
		}			
	}
	else if(g_Reset_Opt)
	{//复位滤芯功能
		if (g_Reset_Opt == RESET_CF)
		{
			if (s_disflash >= 5)
			{//闪烁
				FilterPP_leddis_fun();
			}
			FilterMRO_leddis_fun();
		}
		else
		{
			FilterPP_leddis_fun();
			if (s_disflash >= 5)
			{//闪烁
				FilterMRO_leddis_fun();
			}
		}
	}
  	else if ((g_State_Work >= C_WorkState_RstFClrB) && (g_State_Work <= C_WorkState_HolidayClr))
	{//冲洗
		if (s_disflash >= 5)
		{
			s_Leddis_buf.ledbits.b_Led_cfb = 1;		// CF 蓝色灯闪烁
			s_Leddis_buf.ledbits.b_Led_rob = 1;		// RO 蓝色灯闪烁
		}
	}
	// 在制水状态中的 指示灯的显示
  	else if(g_State_Work == C_WorkState_Water)
	{/*制水*/
		/*CF滤芯(第一级) 报警*/
		if (g_F1.state >= C_FilterState_2) // 
		{// 到期：红色常亮
			s_Leddis_buf.ledbits.b_Led_cfr = 1;
		}
		else if (g_F1.state >= C_FilterState_1)
		{//<= 10% 预警：蓝色闪烁
			if (s_disflash >= 5)
			{
				s_Leddis_buf.ledbits.b_Led_cfb = 1;
			}
		}
		else
		{// 正常：蓝色常亮
			s_Leddis_buf.ledbits.b_Led_cfb = 1;
		}

		/* RO滤芯（第二级）*/
		if (g_F2.state >= C_FilterState_2)
		{// 到期：红色常亮
			s_Leddis_buf.ledbits.b_Led_ror = 1;
		}
		else if (g_F2.state >= C_FilterState_1)
		{//<= 10% 预警：蓝色闪烁
			if (s_disflash >= 5)
			{
				s_Leddis_buf.ledbits.b_Led_rob = 1;
			}
		}
		else
		{// 正常：蓝色常亮
			s_Leddis_buf.ledbits.b_Led_rob = 1;
		}		
	}
	else
	{//待机
		if (g_IDLdelay_Time)
		{
			FilterPP_leddis_fun();
			FilterMRO_leddis_fun();			
		}
	}
}

/*
*@description:龙头显示
*@param:none  
*@param:none
*@return:none
};
*/
void Tap_leddis_fun(void)
{
	if (g_Error_Flag & cf_Error_Work)
	{//故障显示
		if (g_Error_Flag & cf_Error3)
		{/*漏水故障*/
			if (s_disflash >= 5)
			{
				s_Tapdisctl_buf = C_TAP_DISORG;						
			}
			s_tapled_discnt = 0;
		}
		else if(g_Error_Flag & cf_Error8)
		{
			s_tapled_discnt = 0;  //空语句
		}
		else if (g_Error_Flag & cf_Error1)
		{/*超时故障*/
//			s_tapled_discnt++;
//			if (s_tapled_discnt >= 55)
//			{
//				s_tapled_discnt = 0;
//			}
//			if (s_tapled_discnt <= 5)
//			{
//				s_Tapdisctl_buf = C_TAP_DISORG;
//			}
				if (s_disflash >= 5)
				{
					s_Tapdisctl_buf = C_TAP_DISORG;						
				}			 
		}
		else if (g_Error_Flag & cf_Error4)
		{//串货
			if (g_allother_usr_flag.bits.g_f_ledflashslow)
			{
				s_Tapdisctl_buf = C_TAP_DISORG;
			}
		}
		else if (g_Error_Flag & cf_Error5)
		{//数据没有交互
			if (g_allother_usr_flag.bits.g_f_ledflashslow)
			{
				s_Tapdisctl_buf = C_TAP_DISORG;
			}
		}		
    	s_tapled_flash = 0;		
	}
	else
	{
		s_tapled_discnt = 0;
		if (g_State_SW & WorkStateB0_TapHall)
		{//龙头闭合或者高压开关动作
			if ((g_F1.state >= C_FilterState_2)||(g_F2.state >= C_FilterState_2))
			{//到期显示
				s_Tapdisctl_buf = C_TAP_DISORG;
			}
			else if ((g_F1.state >= C_FilterState_1)||(g_F2.state >= C_FilterState_1))
			{//寿命<=10%
				s_tapled_flash++;
				if (s_tapled_flash >= C_TAPFLSH_TIME)
				{//闪烁3S后蓝灯常亮
					s_tapled_flash = C_TAPFLSH_TIME;
					s_Tapdisctl_buf = C_TAP_DISBLUE;
				}
				else
				{
					if (s_disflash >= 5)
					{
						s_Tapdisctl_buf = C_TAP_DISORG;
					}
				}
			}
			else
			{//正常
				s_Tapdisctl_buf = C_TAP_DISBLUE;
				s_tapled_flash = 0;
			}
		}
		else
		{//龙头断开
			s_tapled_flash = 0;
		}
	}
}
/*
*@description:待机显示时间处理
*@param:none  
*@param:none
*@return:none
};
*/
void Idle_time_mainloop(void)
{
	if (g_Error_Flag & cf_Error_Work)
	{
		g_IDLdelay_Time = WITETOIDLE_TIME;         //赋值待机时间		
	}
	else if ((g_State_Work >= C_WorkState_Water) && (g_State_Work <= C_WorkState_HolidayClr))
	{//工作中
		g_IDLdelay_Time = WITETOIDLE_TIME;        //制水赋值待机时间
	}
	else
	{//待机
		if (g_wifi_autodisled)
		{//打开自动息屏
			if (g_IDLdelay_Time)
			{
				g_IDLdelay_Time--; // 1分钟后熄灭
			}			
		}
		else
		{
			g_IDLdelay_Time = WITETOIDLE_TIME;         //赋值待机时间
		}
	}	
}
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
		s_Leddis_buf.ledbits.b_Led_cfb = 1;	
		break;
		case C_FilterState_1:	
		s_Leddis_buf.ledbits.b_Led_cfb = 1;		
		break;
		case C_FilterState_2:
		s_Leddis_buf.ledbits.b_Led_cfr = 1;		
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
		s_Leddis_buf.ledbits.b_Led_rob = 1;			
		break;
		case C_FilterState_1:
		s_Leddis_buf.ledbits.b_Led_rob = 1;		
		break;
		case C_FilterState_2:
		s_Leddis_buf.ledbits.b_Led_ror = 1;	
		break;
		default:
			break;
	}	
}

/*
*@description:Factory_leddis_fun 厂测显示
*@param:none  
*@param:none
*@return:none
};
*/
void Factory_leddis_fun(void)
{
	/*显示板显示.根据拨码情况*/
	if (g_Dip_SW_sta == PROC_400G_OPT)
	{//寿命显示蓝灯
		if (g_State_SW & WorkStateB0_SWL)
		{
		   	if(s_disflash >= 5)				 
			 	s_Leddis_buf.ledbyte = 0x55; 	
		}
		else
		{
		  	s_Leddis_buf.ledbyte = 0x55;
		}

	}
	else if (g_Dip_SW_sta == 0)
	{//寿命灯显示红色
		if (g_State_SW & WorkStateB0_SWL)
		{
		    if(s_disflash >= 5)				 
				s_Leddis_buf.ledbyte = 0xAA; 
		
		}
		else
		{
			s_Leddis_buf.ledbyte = 0xAA;		
		}
		
	}
	/*龙头灯显示*/
	if (g_State_SW & WorkStateB0_TapHall)
	{//霍尔开关动作
		if (s_disflash >= 5)
		{//龙头显示蓝灯
			s_Tapdisctl_buf = C_TAP_DISBLUE;
		}
		else
		{//龙头显示橙灯
			s_Tapdisctl_buf = C_TAP_DISORG;
		}
	}	
}


