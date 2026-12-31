//*****************************************************************************************************************	
//Copyright: chipsun 2020
//File name: filter_cal.c
//brief RO机滤芯寿命计算3级
//Author: 
//Version: V00
//Description:滤芯寿命计算

//Others:
//Log:20201117 初版
//*****************************************************************************************************************	
#include "..\USER_APP\inc\app_filter_deal.h"
#include "..\USER_APP\inc\app_work_Statues.h"
#include "..\USER_HALL\inc\api_uart_protocol.h"
#include "..\USER_APP\inc\app_key_deal.h"
#include "..\USER_APP\inc\app_wifi_app.h"
#include "..\USER_HALL\inc\api_pwmbuzz_drv.h"
//*****************************************************************************************************************	
/*滤芯寿命时基*/

//*****************************************************************************************************************	
xdata CS_TwoByte_Type g_dis_spec = {0x0000}; //显示板的规格型号
xdata uint8_t g_dis_softver = 0; //显示板的软件版本号

xdata Filter_t g_F1 = {0,0,0,0,0};		//滤芯CF
xdata Filter_t g_F2 = {0,0,0,0,0};		//滤芯RO
//xdata Filter_t g_F3 = {0,0,0,0,0};	//滤芯CB

xdata uint32_t g_F1_FlowAcc = 0;
xdata uint32_t g_F2_FlowAcc = 0;
//xdata uint32_t g_F3_FlowAcc = 0;

xdata uint8_t g_F1_Percent = 100;        //滤芯1剩余寿命百分比
xdata uint8_t g_F2_Percent = 100;        //滤芯2剩余寿命百分比

xdata uint16_t g_Flife_L = 0;          //生活水脉冲
/*Private Variable------------------------------*/
static xdata uint8_t s_F1TimeCnt_24h = 0; //滤芯1 24小时存储
static xdata uint8_t s_F2TimeCnt_24h = 0; //滤芯2 24小时存储
//static xdata uint8_t s_F3TimeCnt_24h = 0; //滤芯3 24小时存储

static xdata uint8_t s_filcal_8u_buf1 = 0;  //计算8bit的字节缓存
static xdata uint32_t s_filcal_32u_buf1 = 0; //计算用32字节的缓存

static xdata uint8_t s_cfpur_L = 0;      //
static xdata uint8_t s_cflife_L = 0;     //
//*****************************************************************************************************************	
/*location function--------------------------------------*/
void Filter_TimerCal(void);
void Filter_FlowCal(void);
void FilterReset(void);
void FilterState_Cal(uint16_t d_Timer,uint16_t d_Flow,uint16_t c_TimerSet,uint16_t c_FlowSet,uint8_t *d_State);
void Filter1Percent_Cal(void);
void Filter2Percent_Cal(void);
/**5ms
*@ Description:滤芯寿命计算
* @param req - none
* @param ind - none
* @return none
*/
void filterCal_mainloop(void)
{
	Filter_TimerCal();
	Filter_FlowCal();
	FilterState_Cal(g_F1.time_h,g_F1.flow,C_F1TOTALLIFE_HOUR,C_F1TOTALLIFE_L,&g_F1.state);
  FilterState_Cal(g_F2.time_h,g_F2.flow,C_F2TOTALLIFE_HOUR,C_F2TOTALLIFE_L,&g_F2.state);
  Filter1Percent_Cal();
  Filter2Percent_Cal();	
	FilterReset();
}

//*****************************************************************************************************************	
//*@ Description:滤芯复位的函数
//* @param req - none
//* @param ind - none
//* @return none
//*****************************************************************************************************************	
void FilterReset(void)
{
	if(g_RstFilter_cmd == C_RST_ALL_FILTER)
	{
		/*恢复出厂设置*/
		g_F1.sec = 0;
		g_F1.Liter = 0;
		g_F1.flow = 0;
    g_F1_FlowAcc = 0;
		g_F1.time_h = 0;
		g_F1.state = C_FilterState_0;
		
		g_F2.Liter = 0;
		g_F2.flow = 0;
    g_F2_FlowAcc = 0;
		g_F2.sec = 0;
		g_F2.time_h = 0;
		g_F2.state = C_FilterState_0;
		
		g_KeyType &= ~SHIELDPROTECT_OK;		// 解除.屏蔽泵超时保护
		g_KeyType &= ~SHIELDFREQONOFF_OK;	// 解除.屏蔽泵频繁启停保护
		g_KeyType &= ~SKIPWASH_OK;       //跳过冲洗OK
    g_KeyType &= ~SHIELDHOLYCLR_OK;	// 解除.屏蔽回流冲洗	
    g_KeyType &= ~SHIELDNOUSERCLR_OK;	// 解除.屏蔽简易鲜活水			
		g_Force_ClrTimer = C_WorkForceCLrT_1min;	//强制冲洗 1分钟  记忆旗标		
		g_FClrWarnTimer = C_WorkWarnClrT_30min;		//膜后冲洗 记忆剩余冲洗时间	
		g_RstFilter_cmd = 0x00;
    /*上报WiFi首次冲洗标志位*/		
    g_WIFIFLASH_f.bits.b_flash_first = 1;			
	}
	
	if(g_RstFilter_cmd & C_RST_CF_FILTER)
	{
		/*复位CF滤芯*/
		g_F1.Liter = 0;
		g_F1.flow = 0;
    g_F1_FlowAcc = 0;
		g_F1.sec = 0;
		g_F1.time_h = 0;
		g_F1.state = C_FilterState_0;
		
		g_Force_ClrTimer = C_WorkForceCLrT_1min;			//强制冲洗 1分钟  记忆旗标
		if (g_FClrWarnTimer < C_WorkWarnClrT_15min)
		{//
			g_FClrWarnTimer = C_WorkWarnClrT_15min;				//膜后冲洗15min			
		}
//		g_KeyType &= ~CF_RESER_OK;
		g_WIFIFLASH_f.bits.b_flash_pccclr = 1;
		g_WIFIAPP_f.bits.b_WifiF1RST_U = 1;           //
		BuzzConfig_fun(10,1,1);		
    g_RstFilter_cmd &= ~C_RST_CF_FILTER;		
	}
	
	if(g_RstFilter_cmd & C_RST_RO_FILTER)
	{
		g_F2.Liter = 0;
		g_F2.flow = 0;
    g_F2_FlowAcc = 0;
		g_F2.sec = 0;
		g_F2.time_h = 0;
		g_F2.state = C_FilterState_0;

    g_Force_ClrTimer = C_WorkForceCLrT_1min;			//强制冲洗 1分钟  记忆旗标		
		g_FClrWarnTimer = C_WorkWarnClrT_30min;					//膜后冲洗
		g_WIFIFLASH_f.bits.b_flash_roclr = 1;
    g_WIFIAPP_f.bits.b_WifiF2RST_U = 1;	            // 
		BuzzConfig_fun(10,1,1);			
		g_RstFilter_cmd &= ~C_RST_RO_FILTER;		
	}
}

/**5ms
*@ Description:滤芯时间寿命计算
* @param req - none
* @param ind - none
* @return none
*/
void Filter_TimerCal(void)
{
// 滤芯1寿命时间 累计
	if((g_FilterAcc_CMD & C_Disp_AccT) != C_Disp_AccT)
	{
		if (g_F1.sec >= C_FILTER_1H_HOUR)
		{
			g_F1.sec = 0;
			s_F1TimeCnt_24h++;
			if (s_F1TimeCnt_24h >= 24)
			{
				s_F1TimeCnt_24h = 0;
				g_F1.time_h += 24;
				if (g_F1.time_h >= C_FILTER_MAX_NUM)
				{
					g_F1.time_h = C_FILTER_MAX_NUM;
				}				
			}
		}
		
	// 滤芯2寿命时间 累计
		if (g_F2.sec >= C_FILTER_1H_HOUR)
		{
			g_F2.sec = 0;
			s_F2TimeCnt_24h++;
			if (s_F2TimeCnt_24h >= 24)
			{
				s_F2TimeCnt_24h = 0;
				g_F2.time_h += 24;
				if (g_F2.time_h >= C_FILTER_MAX_NUM)
				{
					g_F2.time_h = C_FILTER_MAX_NUM;
				}				
			}				
		}
	}
	else
	{
		if (g_F1.sec >= 1)
		{
			g_F1.sec = 0;
			g_F1.time_h += 24;
			if (g_F1.time_h >= C_FILTER_MAX_NUM)
			{
				g_F1.time_h = C_FILTER_MAX_NUM;
			}
		}
		
		// 滤芯2寿命时间 累计
		if (g_F2.sec >= 1)
		{
			g_F2.sec = 0;
			g_F2.time_h += 24;
			if (g_F2.time_h >= C_FILTER_MAX_NUM)
			{
				g_F2.time_h = C_FILTER_MAX_NUM;
			}
		}
	}
}
/**5ms
*@ Description:滤芯流量寿命计算
* @param req - none
* @param ind - none
* @return none
*/
void Filter_FlowCal(void)
{
	//滤芯1流量累积
//	if ((g_FilterAcc_CMD & C_Disp_AccF) == C_Disp_AccF){
		/*流量加速1000倍*/
//		if (g_F1.Liter >= 1){
//			g_F1.Liter = 0;
//			if (g_F1_FlowAcc <= C_FILTER_10MAX_NUM){
//				g_F1_FlowAcc += C_F1_ACC_Flow_10L;
//			}
//			g_F1.flow = (uint16_t)(g_F1_FlowAcc/10);
//		}
		
//		if (g_F2.Liter >= 1){
//			g_F2.Liter = 0;
//			if (g_F2_FlowAcc <= C_FILTER_10MAX_NUM){
//				g_F2_FlowAcc += C_F2_ACC_Flow_10L;
//			}
//			g_F2.flow = (uint16_t)(g_F2_FlowAcc/10);
//		}				
//	}
//	else {
		/*滤芯1流量累积*/
//		if (g_F1.Liter >= C_CLEANWAT_PULSE_10L){
//		 g_F1.Liter = 0;
//		 g_F1.flow += 10;			
//		}
		if (g_F1.Liter >= C_CLEANWAT_PULSE)
		{
			g_F1.Liter = 0;
			s_cfpur_L++;
		}		
		if (g_Flife_L >= C_FLOW_PLUSE)
		{
			g_Flife_L = 0;
			s_cflife_L++;
		}
		if ((s_cfpur_L + s_cflife_L) >= 10)
		{
			s_cfpur_L = 0;
			s_cflife_L = 0;
		  g_F1.flow += 10;			
		}
		//滤芯2流量累积
		if (g_F2.Liter >= C_FLOW_PLUSE_10L){
		 g_F2.Liter = 0;
		 g_F2.flow += 10;
		}			
//	}	
	/*数值限制*/
	if (g_F1.flow >= C_FILTER_MAX_NUM){
		g_F1.flow = C_FILTER_MAX_NUM;
	 }
	if (g_F2.flow >= C_FILTER_MAX_NUM){
		g_F2.flow = C_FILTER_MAX_NUM;
	 }	
}

//*****************************************************************************************************************	
//*@ Description:计算滤芯寿命状态 5MS
//* @param req - none
//* @param ind - none
//* @return none
//*****************************************************************************************************************	
void FilterState_Cal(uint16_t d_Timer,uint16_t d_Flow,uint16_t c_TimerSet,uint16_t c_FlowSet,uint8_t *d_State)
{
	xdata uint8_t d_state_Temp = 0;
	/*滤芯寿命时间计算*/
	if(d_Timer >= c_TimerSet)
	{
		d_state_Temp = C_FilterState_2;
	}
	else if(d_Timer >= (c_TimerSet - C_FILTER_TIMEMIN))
	{
		d_state_Temp = C_FilterState_1;
	}
	else 
	{
		d_state_Temp = C_FilterState_0;
	}
	*d_State = d_state_Temp;
	
	/*滤芯寿命流量计算*/
	if(d_Flow >= c_FlowSet)
	{
		d_state_Temp = C_FilterState_2;
	}
	else if(d_Flow >= (c_FlowSet - C_FILTER_FLOWMIN))
	{
		d_state_Temp = C_FilterState_1;
	}
	else 
	{
		d_state_Temp = C_FilterState_0;
	}
	
	if(d_state_Temp > *d_State)
	{
		*d_State = d_state_Temp;
	}
}

/**
*@ Description:滤芯1寿命百分比计算
* @param req - none
* @param ind - none
* @return none
*/
void Filter1Percent_Cal(void)
{
	xdata uint8_t time1_percent_buf = 0;
	xdata uint8_t flow1_percent_buf = 0;	
	/*滤芯时间剩余百分比计数*/
	if (g_F1.time_h >= C_F1TOTALLIFE_HOUR)
	{
		time1_percent_buf = 0;
	}
	else
	{
		s_filcal_32u_buf1 = C_F1TOTALLIFE_HOUR - g_F1.time_h;
		s_filcal_32u_buf1 = s_filcal_32u_buf1*100;
		time1_percent_buf = (uint8_t)(s_filcal_32u_buf1 / C_F1TOTALLIFE_HOUR);
		if (s_filcal_32u_buf1 % C_F1TOTALLIFE_HOUR)
		{//除不尽的百分比加1
			time1_percent_buf += 1;
		}
	}
	/*滤芯流量剩余百分比计数*/
	if (g_F1.flow > C_F1TOTALLIFE_L)
	{
		flow1_percent_buf = 0;
	}
	else
	{
		s_filcal_32u_buf1 = C_F1TOTALLIFE_L - g_F1.flow;
		s_filcal_32u_buf1 = s_filcal_32u_buf1 * 100;
		flow1_percent_buf = (uint8_t)(s_filcal_32u_buf1/C_F1TOTALLIFE_L);
		if (s_filcal_32u_buf1 % C_F1TOTALLIFE_L)
		{//除不尽的百分比加1
			flow1_percent_buf += 1;
		}		
	}
	if (time1_percent_buf < flow1_percent_buf)
	{//流量寿命剩余比较少
		s_filcal_8u_buf1 = time1_percent_buf;
	}
	else
	{//流量寿命剩余比较少
		s_filcal_8u_buf1 = flow1_percent_buf;
	}
	if (s_filcal_8u_buf1 != g_F1_Percent)
	{//百分比有变化
		g_F1_Percent = s_filcal_8u_buf1;
	}
}

/**
*@ Description:滤芯2寿命百分比计算
* @param req - none
* @param ind - none
* @return none
*/
void Filter2Percent_Cal(void)
{
	xdata uint8_t time2_percent_buf = 0;
	xdata uint8_t flow2_percent_buf = 0;	
	/*滤芯时间剩余百分比计数*/
	if (g_F2.time_h >= C_F2TOTALLIFE_HOUR)
	{
		time2_percent_buf = 0;
	}
	else
	{
		s_filcal_32u_buf1 = C_F2TOTALLIFE_HOUR - g_F2.time_h;
		s_filcal_32u_buf1 = s_filcal_32u_buf1*100;
		time2_percent_buf = (uint8_t)(s_filcal_32u_buf1 / C_F2TOTALLIFE_HOUR);
		if (s_filcal_32u_buf1 % C_F2TOTALLIFE_HOUR)
		{//除不尽的百分比加1
			time2_percent_buf += 1;
		}
	}
	/*滤芯流量剩余百分比计数*/
	if (g_F2.flow > C_F2TOTALLIFE_L)
	{
		flow2_percent_buf = 0;
	}
	else
	{
		s_filcal_32u_buf1 = C_F2TOTALLIFE_L - g_F2.flow;
		s_filcal_32u_buf1 = s_filcal_32u_buf1 * 100;
		flow2_percent_buf = (uint8_t)(s_filcal_32u_buf1/C_F2TOTALLIFE_L);
		if (s_filcal_32u_buf1 % C_F2TOTALLIFE_L)
		{//除不尽的百分比加1
			flow2_percent_buf += 1;
		}		
	}
	if (time2_percent_buf < flow2_percent_buf)
	{//流量寿命剩余比较少
		s_filcal_8u_buf1 = time2_percent_buf;
	}
	else
	{//流量寿命剩余比较少
		s_filcal_8u_buf1 = flow2_percent_buf;
	}
	if (s_filcal_8u_buf1 != g_F2_Percent)
	{//百分比有变化
		g_F2_Percent = s_filcal_8u_buf1;
	}	
}

