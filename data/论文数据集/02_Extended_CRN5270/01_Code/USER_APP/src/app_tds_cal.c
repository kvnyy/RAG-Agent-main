/*************************************************
Copyright: chipsun 2020
File name: tds_cal.c
Author: 
Version: V00
Description:tds对应的状态计算

Others:
Log:20200611 初版
*************************************************/
/*include---------------------------------------*/
#include "..\USER_APP\Inc\app_tds_cal.h"
#include "..\USER_APP\inc\app_work_statues.h"
/*define---------------------------------------*/
/*4MS时机*/
#define TDSCAL_TIMEBASE_MS  (50)        

/**/
#define C_TDSSAVE_TIME    (20*10)     //tds存储的时间间隔10S
#define C_TDSDIS_TIME_45S (20*45)     //tds预处理显示45S
#define C_TDSDIS_TIME_60S (20*60)     //制水1min之后
#define C_TDSDIS_TIME_20S (20*20)     //制水20S之后
#define C_TDSDIS_TIME_3S (20*3)     //制水3S之后
#define C_TDSIN_DIS_INV   (20*10)     //原水显示的TDS间隔 
/*globle variable------------------------------*/
xdata TDS_Param_t TDSIN_Param = {0,0};  //进水TDS参数
xdata TDS_Param_t TDSOUT_Param = {0,0};  //出水TDS参数
xdata uint16_t g_TDSOUT_Last = 0;//TDS出水过滤阀值
xdata uint16_t g_TdsOut_Dis = 0;//用于显示的TDS值 
xdata uint16_t g_TdsOutLast_dis = 0;//用于处理从龙头冲洗转到制水时TDS显示

/*原水显示缓存*/
xdata uint16_t g_TdsIn_Dis = 0; //原水显示 
bit g_TdsIn_dis_f = 0;     //
/*Private function-----------------------------*/
static xdata uint8_t s_TDSCal_50ms = 0; //50ms处理显示时基
static xdata uint8_t s_tdsrand_value = 0; //45s内TDS的随机跳变数1-3

static xdata uint16_t s_Tdsdistime_Cnt = 0;//TDS显示的时间计时
static xdata uint16_t s_TdsSaveT_cnt = 0;  //Tds存储的时间计时
static xdata uint16_t s_TdsDis_buf = 0;    //TDS显示缓存
static xdata uint16_t s_TdsOut_Filter = 0; //TDS滤波显示

static xdata uint16_t s_TdsWrn_time = 0;  //膜后冲洗时间计时
/*原水*/
static xdata uint16_t s_TdsInDisTime_cnt = 0; //TDS原水显示的时间间隔
static xdata uint16_t s_TdsInDis_buf = 0;     //TDS原水显示缓存

bit s_TdsSave_bit_f = 0; //TDS数值存储
bit s_poweron_f = 0; //上电待机的时候显示的数值等于上一次的数值
bit s_Wateroff_f = 0; //退出制水，再进入制水的时候前45S要显示上一次的TDS值
/*function-------------------------------------*/
/**
*@ Description:TDS状态计算函数
* @param req - none
* @param ind - none
* @return none
*/
void TDS_cal_mainloop(void)
{
	  TDS_Capture_Mainloop();
		TDSIN_Param = Get_TDS_Parameters(0);
		TDSOUT_Param = Get_TDS_Parameters(1);
	  /*50ms处理*/
	  s_TDSCal_50ms++;
	  if(s_TDSCal_50ms >= 5)
		{
			s_TDSCal_50ms = 0;
			if(!s_poweron_f)
			{
				s_TdsDis_buf = g_TdsOutLast_dis;
				s_poweron_f = 1;
				s_TdsInDis_buf = TDSIN_Param.TDS_Value;
			}
			if(TDSOUT_Param.TDS_Value > s_TdsOut_Filter)
			{
				s_TdsOut_Filter = TDSOUT_Param.TDS_Value;
			}
			else if (s_TdsOut_Filter > (TDSOUT_Param.TDS_Value + 3))
			{
				s_TdsOut_Filter = TDSOUT_Param.TDS_Value + 1;
			}
			
			/*预处理*/
			if(g_State_Work == C_WorkState_FClrWarn)
			{//膜后冲洗
				g_TdsOutLast_dis = TDSOUT_Param.TDS_Value;
				s_TdsDis_buf = TDSOUT_Param.TDS_Value;
				if (s_TdsWrn_time <= C_TDSDIS_TIME_3S)
				{
					s_TdsWrn_time++;
					g_TdsIn_dis_f = 1;
				}
				else
				{
					g_TdsIn_dis_f = 0;
				}
			}
			else if (g_State_Work == C_WorkState_Water)
			{//制水状态
				s_TdsWrn_time = 0;
				
				if (s_Wateroff_f)
				{//关龙头，再制水
					s_Wateroff_f = 0;
					s_TdsDis_buf = g_TDSOUT_Last;
					g_TdsOutLast_dis = g_TDSOUT_Last;
				}
				s_Tdsdistime_Cnt++;
				if (s_Tdsdistime_Cnt > C_TDSDIS_TIME_20S)
				{//实时显示
					s_Tdsdistime_Cnt = C_TDSDIS_TIME_20S+2;
					s_TdsDis_buf = s_TdsOut_Filter;
					g_TdsOutLast_dis = s_TdsOut_Filter;
					s_TdsSaveT_cnt++;
					if (s_TdsSaveT_cnt >= C_TDSSAVE_TIME)
					{//10s间隔存储一次
						s_TdsSaveT_cnt = 0;
						if (g_TDSOUT_Last >= (TDSOUT_Param.TDS_Value + 3))
						{//TDS数值减小超过3
							s_TdsSave_bit_f = 1;
						}
						else if (TDSOUT_Param.TDS_Value >= (g_TDSOUT_Last + 3))
						{//TDS数值增大超过3
							s_TdsSave_bit_f = 1;
						}						
					}
					g_TdsIn_dis_f = 0;
				}
				else if (s_Tdsdistime_Cnt == C_TDSDIS_TIME_20S)
				{//1min存储,看值是否有变化			
					s_TdsSaveT_cnt = C_TDSSAVE_TIME;
					s_TdsDis_buf = s_TdsOut_Filter;
					g_TdsOutLast_dis = s_TdsOut_Filter;
					g_TdsIn_dis_f = 0;
				}				
//				else if (s_Tdsdistime_Cnt >= C_TDSDIS_TIME_45S)
//				{//制水超过45S
//					s_TdsDis_buf = s_TdsOut_Filter;
//					g_TdsOutLast_dis = s_TdsOut_Filter;
//				}
				else if (s_Tdsdistime_Cnt <= C_TDSDIS_TIME_3S)
				{//
					g_TdsIn_dis_f = 1;
				}
				else
				{//不足45S
					s_tdsrand_value = (uint8_t)(TDSOUT_Param.TDS_Value % 3);
					s_TdsOut_Filter = g_TdsOutLast_dis + s_tdsrand_value;
					s_TdsDis_buf = g_TdsOutLast_dis + s_tdsrand_value;
					g_TdsIn_dis_f = 0;
				}
			}
			else
			{
				s_TdsWrn_time = 0;
				
				s_Tdsdistime_Cnt = 0;
				s_TdsSaveT_cnt = 0;
				/*龙头关闭，再开启45S也要显示也要显示之前的TDS值*/
				s_Wateroff_f = 1;
				g_TdsIn_dis_f = 0;
			}
			/*存储TDS*/
			if (s_TdsSave_bit_f)
			{
				s_TdsSave_bit_f = 0;
				g_TDSOUT_Last = TDSOUT_Param.TDS_Value;
			}
			/*限制水质显示不为0*/
			g_TdsOut_Dis = s_TdsDis_buf;
			if (g_TdsOut_Dis == 0)
			{//当为0的时候显示1
				g_TdsOut_Dis = 1;
			}	
      /*原水处理*/
			if ((g_State_Work >= C_WorkState_Water) && (g_State_Work <= C_WorkState_HolidayClr))
			{
				s_TdsInDis_buf = TDSIN_Param.TDS_Value;
				s_TdsInDisTime_cnt = 0;
			}
			else
			{//待机
				s_TdsInDisTime_cnt++;
				if (s_TdsInDisTime_cnt >= C_TDSIN_DIS_INV)
				{//10S更新一次数值
					s_TdsInDisTime_cnt = 0;
					s_TdsInDis_buf = TDSIN_Param.TDS_Value;
				}
			}
      if (s_TdsInDis_buf == 0)
			{
        s_TdsInDis_buf = 1;
			}	
      g_TdsIn_Dis = s_TdsInDis_buf;		
		}
}







