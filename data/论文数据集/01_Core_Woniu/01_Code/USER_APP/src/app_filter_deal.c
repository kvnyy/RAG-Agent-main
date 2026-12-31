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
#include "api_mix_io.h"
#include "api_canane_wifi_protocol.h"
#include "app_filter_deal.h"
#include "app_work_Statues.h"
#include "api_uart_protocol.h"
#include "app_key_deal.h"
#include "app_wifi_app.h"

//*****************************************************************************************************************	
/*滤芯寿命时基*/

//*****************************************************************************************************************	
//xdata CS_TwoByte_Type g_dis_spec = {0x0000}; //显示板的规格型号
//xdata uint8_t g_dis_softver = 0; //显示板的软件版本号
/*滤芯总寿命*/
uint16_t  g_F1TotalLife_H = 8640;  //滤芯1总时间寿命，默认寿命
uint16_t  g_F2TotalLife_H = 25920; //滤芯2总时间寿命，默认寿命
uint16_t  g_F1TotalLife_Flow = 3300; //滤芯1流量总寿命.泵时间，分钟存55H*60 = MIN
uint16_t  g_F2TotalLife_Flow = 8400; //滤芯2流量总寿命.泵时间，分钟存140H*60 = MIN
uint16_t  g_F1min_H = 864;         //滤芯1预警时间，总寿命的10%
uint16_t  g_F2min_H = 2592;        //滤芯2预警时间，总寿命的10%
uint16_t  g_F1min_flow = 330;    //滤芯1流量预警，总寿命的10%
uint16_t  g_F2min_flow = 840;    //滤芯2流量预警，总寿命的10%
uint8_t   g_F2_500ml = 30;       //400G的流速是1L/MIN，一个塑料瓶的大小是500ml，所以是500/1000*60 = 30S
uint8_t   g_F2_500ML_MOD = 2;    //400G的流速是1L/MIN，是500ML的2倍 1000/500 = 2;
uint8_t   g_F2_1000ML_MOD = 10;  //由于纯水流量都是按1min存储一次的，为了同步，1.0L/min相当于1.0倍，再放大10倍 
uint8_t   g_FILTERRAW_MOD = 15;  //由于原水流量都是按1min存储一次的，为了同步，1.5L/min相当于1.5倍，再放大10倍
/*滤芯寿命*/
Filter_t g_F1 = {0,0,0,0,0};		//滤芯CF
Filter_t g_F2 = {0,0,0,0,0};		//滤芯RO
uint32_t g_F2_AllFlow_L = 0;   //总的流量值
uint16_t g_F2_Daily_L = 0;     //日饮用水量
uint32_t g_Watervoltotal_L = 0;  //总的原水数量
uint16_t g_watervoldaily_L = 0;  //日累计用水量
uint16_t g_purifiedtimetotal_T = 0;//累计制水时间
uint16_t g_uptime_T = 0; //累计运行时间
uint16_t g_usagecounttotal = 0;//累计使用次数
uint8_t g_usagecountdaily = 0;//日使用次数
uint8_t g_savebottle_rem = 0; //节省塑料瓶余数

//xdata Filter_t g_F3 = {0,0,0,0,0};	 //滤芯CB
uint8_t g_F1_Percent = 100;  //滤芯1剩余寿命百分比
uint8_t g_F2_Percent = 100;  //滤芯2剩余寿命百分比
uint32_t g_F2_Remain_H = 0;   //滤芯2剩余寿命(小时)=min(时间折算,流量折算)

uint8_t g_rawwater_pulse = 0; //原水使用流量
uint16_t g_rawwater_pulse_point = 0;//原水的流量脉冲计数小数部分

uint8_t g_f_lifecfg_ok = 0;               //寿命配置OK，才能进行相关的寿命计算
/*Private Variable------------------------------*/
static uint8_t s_DipSW_laststa = 0;   //拨码开关的数值，之前的，查看拨码开关是否有变动，用于指示机型寿命
static uint16_t s_temp_buf1_16u = 0,s_temp_buf2_16u = 0,s_temp_buf3_16u = 0,s_temp_buf4_16u = 0;
static uint8_t s_temp_buf1_8u = 0;
static uint32_t s_filcal_32u_buf1 = 0;
static uint8_t s_water_1h_cnt = 0;
//static xdata uint8_t s_F1TimeCnt_24h = 0; //滤芯1 24小时存储
//static xdata uint8_t s_F2TimeCnt_24h = 0; //滤芯2 24小时存储
//static xdata uint8_t s_F3TimeCnt_24h = 0; //滤芯3 24小时存储
//*****************************************************************************************************************	
/*location function--------------------------------------*/
void Filterlife_Cfg(void);
void Filter_TimerCal(void);
void Filter_FlowCal(void);
void FilterReset(void);
//void FilterState_Cal(uint16_t d_Timer,uint16_t d_Flow,uint16_t c_TimerSet,uint16_t c_FlowSet,uint8_t *d_State);
void FilterState_Cal(uint16_t d_Timer,uint16_t d_Flow,uint8_t *d_State,uint8_t filter_num);
void Filter1Percent_Cal(void);
void Filter2Percent_Cal(void);
void Filter2Remain_Cal(void);
/**5ms
*@ Description:滤芯寿命计算
* @param req - none
* @param ind - none
* @return none
* @note 10ms处理滤芯寿命计算
*/
void filterCal_mainloop(void)
{
	/*寿命参数配置*/
	Filterlife_Cfg();			// 寿命配置
	/*寿命参数计算*/
	if (g_f_lifecfg_ok)
	{//寿命参数配置完成
		Filter_FlowCal();		// 流量计算
		Filter_TimerCal();		// 时间计算
		FilterState_Cal(g_F1.time_h,g_F1.flow,&g_F1.state,1); 	 // CF状态计算
		FilterState_Cal(g_F2.time_h,g_F2.flow,&g_F2.state,2);	 // RO状态计算
		Filter1Percent_Cal();	// CF百分比计算
		Filter2Percent_Cal();	// RO百分比计算
		Filter2Remain_Cal();	// RO剩余寿命计算
	}
	FilterReset();
	/*日计数清零*/
	if (g_wf_nettime_info.net_time_info.hour == WIFI_CLRDAILYDATA_T)
	{
		if (!g_work_usr_flag.bits.g_f_00time_clrlock)
		{
			g_watervoldaily_L = 0;
			g_usagecountdaily = 0;
			g_F2_Daily_L = 0;
			g_work_usr_flag.bits.g_f_00time_clrlock = 1;	
		}
	}
	else
	{
		g_work_usr_flag.bits.g_f_00time_clrlock = 0;
	}
}

//*****************************************************************************************************************	
//*@ Description:总寿命配置
//* @param req - none
//* @param ind - none
//* @return none
//*****************************************************************************************************************	
void Filterlife_Cfg(void)
{
	if (s_DipSW_laststa != g_Dip_SW_sta)
	{
		switch (g_Dip_SW_sta)
		{
			case PROC_400G_OPT:
				g_F1TotalLife_H = 8760;
				g_F2TotalLife_H = 26280;
				g_F1TotalLife_Flow = 3300; //55H*60
				g_F2TotalLife_Flow = 8400; //140*60
				g_F1min_H = 876;           //总寿命的10%，所以总寿命改了，这个也要改
				g_F2min_H = 2628;          //总寿命的10%，所以总寿命改了，这个也要改
				g_F1min_flow = 330;        //滤芯1流量预警，总寿命的10%	
				g_F2min_flow = 840;        //滤芯2流量预警，总寿命的10%
				g_F2_500ml = 30;
				g_F2_500ML_MOD = 2;
				g_F2_1000ML_MOD = 10;//由于纯水流量都是按1min存储一次的，为了同步，1.5L/min相当于1.5倍，再放大10倍
				g_FILTERRAW_MOD = 15;
				break;
			case PROC_1000G_OPT:
				g_F1TotalLife_H = 8760;
				g_F2TotalLife_H = 26280; 
				g_F1TotalLife_Flow = 3300; //55H*60
				g_F2TotalLife_Flow = 4560; //76*60			  
				g_F1min_H = 876;           //总寿命的10%，所以总寿命改了，这个也要改
				g_F2min_H = 2628;          //总寿命的10%，所以总寿命改了，这个也要改
				g_F1min_flow = 330;        //滤芯1流量预警，总寿命的10%	
				g_F2min_flow = 456;        //滤芯2流量预警，总寿命的10%
				g_F2_500ml = 7;            //500/4100*60 = 7.3  500ML,4.1L/MIN
				g_F2_500ML_MOD = 8;	       //4100/500	 = 8.1
				g_F2_1000ML_MOD = 41;      //由于纯水流量都是按1min存储一次的，为了同步，4.1L/min相当
				g_FILTERRAW_MOD = 63;
				break;
			case PROC_800G_OPT:
				g_F1TotalLife_H = 8760;
				g_F2TotalLife_H = 26280; 
				g_F1TotalLife_Flow = 3300; //55H*60
				g_F2TotalLife_Flow = 5700; //95*60			  
				g_F1min_H = 876;           //总寿命的10%，所以总寿命改了，这个也要改
				g_F2min_H = 2628;          //总寿命的10%，所以总寿命改了，这个也要改
				g_F1min_flow = 330;        //滤芯1流量预警，总寿命的10%	
				g_F2min_flow = 570;        //滤芯2流量预警，总寿命的10%
				g_F2_500ml = 15;           //500/2000*60 = 15  500ML,2L/MIN
				g_F2_500ML_MOD = 4;	       //2000/500	 = 4
				g_F2_1000ML_MOD = 20;      //由于纯水流量都是按1min存储一次的，为了同步，1.5L/min相当于1.5倍，再放大10倍
				g_FILTERRAW_MOD = 31;			
				break;
			default:
				break;			
		}
		s_DipSW_laststa = g_Dip_SW_sta;  //
    	g_f_lifecfg_ok = 1;		
	}
}

//*****************************************************************************************************************	
//*@ Description:滤芯复位的函数
//* @param req - none
//* @param ind - none
//* @return none
//*****************************************************************************************************************	
void FilterReset(void)
{
	if(g_RstFilter_cmd == C_RST_ALL_FILTER) // 来自按键
	{
		/*恢复出厂设置*/
		g_F1.sec = 0;
		g_F1.Liter = 0;
		g_F1.flow = 0;
		g_F1.time_h = 0;
		g_F1.state = C_FilterState_0;
		
		g_F2.Liter = 0;
		g_F2.flow = 0;
		g_F2.sec = 0;
		g_F2.time_h = 0;
		g_F2.state = C_FilterState_0;
		
    	g_F2_AllFlow_L = 0;
		g_F2_Daily_L = 0;
    	g_Watervoltotal_L = 0;
		g_watervoldaily_L = 0;
		g_purifiedtimetotal_T = 0;
		g_uptime_T = 0;
		g_usagecounttotal = 0;
		g_usagecountdaily = 0;
//		g_Force_ClrTimer = C_WorkForceCLrT_5min;	//强制冲洗 5分钟  记忆旗标		
//		g_FClrWarnTimer = C_WorkWarnClrT_30min;		//膜后冲洗 记忆剩余冲洗时间	
		g_RstFilter_cmd = 0x00;
	}
	
	if(g_RstFilter_cmd & C_RST_CF_FILTER)  // 可以从按键和WIFI模块发送复位指令
	{
		/*复位CF滤芯*/
		g_F1.Liter = 0;
		g_F1.flow = 0;
		g_F1.sec = 0;
		g_F1.time_h = 0;
		g_F1.state = C_FilterState_0;
		g_WIFIAPP_f.bits.b_WifiF1RST_U = 1;           // 上报数据给WIFI模块
//		g_KeyType &= ~CF_RESER_OK;
    	g_RstFilter_cmd &= ~C_RST_CF_FILTER;		
	}
	
	if(g_RstFilter_cmd & C_RST_RO_FILTER)  // 可以从按键和WIFI模块发送复位指令
	{
		g_F2.Liter = 0;
		g_F2.flow = 0;
		g_F2.sec = 0;
		g_F2.time_h = 0;
		g_F2.state = C_FilterState_0;
    	g_WIFIAPP_f.bits.b_WifiF2RST_U = 1;	        // 上报数据给WIFI模块		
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
			g_F1.time_h += 1;
			g_uptime_T +=1;
			if (g_F1.time_h >= C_FILTER_MAX_NUM)
			{
				g_F1.time_h = C_FILTER_MAX_NUM;
			}
      		if (g_uptime_T >= C_FILTER_MAX_NUM)
			{
				g_uptime_T = C_FILTER_MAX_NUM;
			}				
		}
		
	// 滤芯2寿命时间 累计
		if (g_F2.sec >= C_FILTER_1H_HOUR)
		{
			g_F2.sec = 0;
			g_F2.time_h += 1;
			if (g_F2.time_h >= C_FILTER_MAX_NUM)
			{
				g_F2.time_h = C_FILTER_MAX_NUM;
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
	if ((g_FilterAcc_CMD & C_Disp_AccF) == C_Disp_AccF)
	{
		/*1S表示1个小时*/
		if (g_F1.Liter >= 1)
		{
			g_F1.Liter = 0;
//			if (g_F1_FlowAcc <= C_FILTER_10MAX_NUM){
//				g_F1_FlowAcc += C_F1_ACC_Flow_10L;
//			}
//			g_F1.flow = (uint16_t)(g_F1_FlowAcc/10);
			g_F1.flow += 60;
		}
		
		if (g_F2.Liter >= 1){
			g_F2.Liter = 0;
//			if (g_F2_FlowAcc <= C_FILTER_10MAX_NUM){
//				g_F2_FlowAcc += C_F2_ACC_Flow_10L;
//			}
//			g_F2.flow = (uint16_t)(g_F2_FlowAcc/10);
			g_F2.flow += 60;
//			g_F2_AllFlow_L += 60;
		}			
	}
	else 
	{
		/*滤芯1流量累积*/
		if (g_F1.Liter >= C_FILTER1_PLUS){
			g_F1.Liter = 0;
			g_F1.flow += 1;			
		}
		//原水流量累积, 1min进入一次 
		if (g_rawwater_pulse >= C_RAWFILTER_PULSE)
		{//原水计算
			g_rawwater_pulse = 0;	
			g_Watervoltotal_L += 1;		// 总的原水数量
			g_watervoldaily_L += 1;		// 每天的原水数量
		}
//		if (g_rawwater_pulse >= C_RAWFILTER_PULSE)
//		{
//			g_rawwater_pulse = 0;
//			g_rawwater_pulse_point += C_RAWFILTER_PULSE_POINT;
//			g_Watervoltotal_L += 1;
//			g_watervoldaily_L += 1;
//		}
//		if (g_rawwater_pulse_point >= C_RAWFILTER_PULSE_10L)
//		{
//			g_rawwater_pulse_point = 0;
//			g_Watervoltotal_L += 1;
//			g_watervoldaily_L += 1;			
//		}
		//滤芯2流量累积
		if (g_F2.Liter >= C_FILTER2_PLUS)
		{
			g_F2.Liter = 0;
			g_savebottle_rem = 0;
			s_water_1h_cnt++;
			g_F2.flow += 1;
			g_F2_AllFlow_L += 1;
			g_F2_Daily_L += 1;
		}
//		if (g_F2.Liter >= C_FILTER2_500ML)
//		{//超过500ML多增加一个塑料瓶
//			g_allother_usr_flag.bits.g_f_savebottle_rem = 1;
//		}
		/*节省塑料瓶*/
		g_savebottle_rem = (uint8_t)(g_F2.Liter / g_F2_500ml);
		
    	if (s_water_1h_cnt >= 60)
		{//1小时
			s_water_1h_cnt = 0;
			g_purifiedtimetotal_T++;
		}			
	}	
	/*数值限制*/
	if (g_F1.flow >= C_FILTER_MAX_NUM)
	{
		g_F1.flow = C_FILTER_MAX_NUM;
	}
	if (g_F2.flow >= C_FILTER_MAX_NUM)
	{
		g_F2.flow = C_FILTER_MAX_NUM;
	}
  	if(g_F2_AllFlow_L >= C_FILTER_DAILY_LIMIT)
	{
		g_F2_AllFlow_L = C_FILTER_DAILY_LIMIT;
	}
  	if (g_Watervoltotal_L >= C_FILTER_ALLMAX_FLOW)
	{
		g_Watervoltotal_L = C_FILTER_ALLMAX_FLOW;
	}	
	if (g_watervoldaily_L >= C_FILTER_MAX_NUM)
	{
		g_watervoldaily_L = C_FILTER_MAX_NUM;
	}
	if (g_purifiedtimetotal_T >= C_FILTER_MAX_NUM)
	{
		g_purifiedtimetotal_T = C_FILTER_MAX_NUM;
	}
}

//*****************************************************************************************************************	
//*@ Description:计算滤芯寿命状态 5MS
//* @param req - filter_num 计算的滤芯 0(1):滤芯1  2：滤芯2  
//* @param ind - none
//* @return none
//*****************************************************************************************************************	
void FilterState_Cal(uint16_t d_Timer,uint16_t d_Flow,uint8_t *d_State,uint8_t filter_num)
{
	switch(filter_num)
	{
		case 1:      //滤芯寿命1
			s_temp_buf1_16u = g_F1TotalLife_H;
			s_temp_buf2_16u = g_F1TotalLife_Flow;
			s_temp_buf3_16u = g_F1min_H;
			s_temp_buf4_16u = g_F1min_flow;
		break;
		case 2:     //滤芯寿命2
			s_temp_buf1_16u = g_F2TotalLife_H;
			s_temp_buf2_16u = g_F2TotalLife_Flow;
			s_temp_buf3_16u = g_F2min_H;
			s_temp_buf4_16u = g_F2min_flow;			
		break;
		default:   //默认滤芯寿命1
			s_temp_buf1_16u = g_F1TotalLife_H;
			s_temp_buf2_16u = g_F1TotalLife_Flow;
			s_temp_buf3_16u = g_F1min_H;
			s_temp_buf4_16u = g_F1min_flow;
		break;			
	}
	/*滤芯寿命时间计算*/
	if(d_Timer >= s_temp_buf1_16u)
	{
		s_temp_buf1_8u = C_FilterState_2;
	}
	else if(d_Timer >= (s_temp_buf1_16u - s_temp_buf3_16u))
	{
		s_temp_buf1_8u = C_FilterState_1;
	}
	else 
	{
		s_temp_buf1_8u = C_FilterState_0;
	}
	*d_State = s_temp_buf1_8u;
	
	/*滤芯寿命流量计算*/
	if(d_Flow >= s_temp_buf2_16u)
	{
		s_temp_buf1_8u = C_FilterState_2;
	}
	else if(d_Flow >= (s_temp_buf2_16u - s_temp_buf4_16u))
	{
		s_temp_buf1_8u = C_FilterState_1;
	}
	else 
	{
		s_temp_buf1_8u = C_FilterState_0;
	}
	
	if(s_temp_buf1_8u > *d_State)
	{
		*d_State = s_temp_buf1_8u;
	}
	
}
//*****************************************************************************************************************	
//*@ Description:滤芯1寿命百分比计算
//* @param req - none
//* @param ind - none
//* @return none
//*****************************************************************************************************************	
void Filter1Percent_Cal(void)
{
	uint8_t time1_percent_buf = 0;
	uint8_t flow1_percent_buf = 0;	
	/*滤芯时间剩余百分比计数*/
	if (g_F1.time_h >= g_F1TotalLife_H)
	{
		time1_percent_buf = 0;
	}
	else
	{
		s_filcal_32u_buf1 = g_F1TotalLife_H - g_F1.time_h;
		s_filcal_32u_buf1 = s_filcal_32u_buf1*100;
		time1_percent_buf = (uint8_t)(s_filcal_32u_buf1 / g_F1TotalLife_H);
		if (s_filcal_32u_buf1 % g_F1TotalLife_H)
		{//除不尽的百分比加1
			time1_percent_buf += 1;
		}
	}
	/*滤芯流量剩余百分比计数*/
	if (g_F1.flow > g_F1TotalLife_Flow)
	{
		flow1_percent_buf = 0;
	}
	else
	{
		s_filcal_32u_buf1 = g_F1TotalLife_Flow - g_F1.flow;
		s_filcal_32u_buf1 = s_filcal_32u_buf1 * 100;
		flow1_percent_buf = (uint8_t)(s_filcal_32u_buf1/g_F1TotalLife_Flow);
		if (s_filcal_32u_buf1 % g_F1TotalLife_Flow)
		{//除不尽的百分比加1
			flow1_percent_buf += 1;
		}		
	}
	if (time1_percent_buf < flow1_percent_buf)
	{//流量寿命剩余比较少
		s_temp_buf1_8u = time1_percent_buf;
	}
	else
	{//流量寿命剩余比较少
		s_temp_buf1_8u = flow1_percent_buf;
	}
	if (s_temp_buf1_8u != g_F1_Percent)
	{//百分比有变化
		g_F1_Percent = s_temp_buf1_8u;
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
	uint8_t time2_percent_buf = 0;
	uint8_t flow2_percent_buf = 0;	
	/*滤芯时间剩余百分比计数*/
	if (g_F2.time_h >= g_F2TotalLife_H)
	{
		time2_percent_buf = 0;
	}
	else
	{
		s_filcal_32u_buf1 = g_F2TotalLife_H - g_F2.time_h;
		s_filcal_32u_buf1 = s_filcal_32u_buf1*100;
		time2_percent_buf = (uint8_t)(s_filcal_32u_buf1 / g_F2TotalLife_H);
		if (s_filcal_32u_buf1 % g_F2TotalLife_H)
		{//除不尽的百分比加1
			time2_percent_buf += 1;
		}
	}
	/*滤芯流量剩余百分比计数*/
	if (g_F2.flow > g_F2TotalLife_Flow)
	{
		flow2_percent_buf = 0;
	}
	else
	{
		s_filcal_32u_buf1 = g_F2TotalLife_Flow - g_F2.flow;
		s_filcal_32u_buf1 = s_filcal_32u_buf1 * 100;
		flow2_percent_buf = (uint8_t)(s_filcal_32u_buf1/g_F2TotalLife_Flow);
		if (s_filcal_32u_buf1 % g_F2TotalLife_Flow)
		{//除不尽的百分比加1
			flow2_percent_buf += 1;
		}		
	}
	if (time2_percent_buf < flow2_percent_buf)
	{//流量寿命剩余比较少
		s_temp_buf1_8u = time2_percent_buf;
	}
	else
	{//流量寿命剩余比较少
		s_temp_buf1_8u = flow2_percent_buf;
	}
	if (s_temp_buf1_8u != g_F2_Percent)
	{//百分比有变化
		g_F2_Percent = s_temp_buf1_8u;
	}	
}


/**
*@ Description:滤芯2(RO)剩余可用时间计算，单位统一为小时
*   滤芯寿命受两个维度约束：时间寿命 和 流量寿命，取两者中较小的作为最终剩余
*   时间维度：直接相减即可
*   流量维度：剩余升数 / 日均升数 = 剩余天数，再 ×24 折算为小时
*   最终结果 = min(时间剩余小时, 流量折算小时)，clamp 到 [0, 65535]
* @param req - none
* @param ind - none
* @return none
*/
void Filter2Remain_Cal(void)
{
    /* 时间维度：剩余小时 = 总时间寿命 ? 已用时间*/
    int32_t time_remain_h = (int32_t)g_F2TotalLife_H - (int32_t)g_F2.time_h;
    if (time_remain_h < 0) time_remain_h = 0;

    /* 流量维度：剩余升数 = 总流量寿命 ? 已用流量*/
    int32_t flow_remain_l = (int32_t)g_F2TotalLife_Flow - (int32_t)g_F2.flow;
    if (flow_remain_l < 0) flow_remain_l = 0;

    /* 估算日均用水量（升/天），优先用今日实际用量，今日为0时用累计平均兜底*/
    uint32_t daily_liters = 0;
    if (g_F2_Daily_L > 0) {
        daily_liters = g_F2_Daily_L;
    } else if (g_F2_AllFlow_L > 0 && g_uptime_T > 0) {
        uint32_t uptime_days = g_uptime_T / 24;
        if (uptime_days == 0) uptime_days = 1;
        daily_liters = g_F2_AllFlow_L / uptime_days;
    }

    /* 流量折算为小时：剩余升数 × 24 / 日均升数 = 剩余小时*/
    int32_t flow_remain_h = 0;
    if (daily_liters > 0 && flow_remain_l > 0) {
        flow_remain_h = (int32_t)(((int64_t)flow_remain_l * 24) / daily_liters);
    } else {
        flow_remain_h = 0;
    }

    /* 取时间/流量两个维度中较小的，clamp到uint16范围后写入全局*/
    int32_t remain = time_remain_h;
    if (flow_remain_h > 0 && flow_remain_h < remain) {
        remain = flow_remain_h;
    }
    if (remain > 65535) remain = 65535;
    g_F2_Remain_H = (uint16_t)remain;
}
