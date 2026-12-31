/*************************************************
Copyright: chipsun 2020
File name: api_hlpress_sw.c
Author: 
Version: V00
Description:高低压开关信号判断

Others:
Log:
*************************************************/
/*include-------------------------------------------------*/
#include "api_mix_io.h"

/*define--------------------------------------------------*/
#define C_SWFILTER  (100/10)                  //开关消抖时间
/*globle variable------------------------------------------*/
/*高低压开关状态*/
uint8_t g_Dip_SW_sta = 0;               //拨码开关状态

/*private variable----------------------------------------*/
static uint8_t s_Dip1FilterEn_Cnt = 0;	//滤波
static uint8_t s_Dip1FilterDn_Cnt = 0;

static uint8_t s_Dip2FilterEn_Cnt = 0;	//滤波
static uint8_t s_Dip2FilterDn_Cnt = 0;
/*function------------------------------------------------*/

/**
*@ Description:高拨码开关处理
* @param req - none
* @param ind - none
* @return none
*/
void DIPSwScan_mainloop(void)
{
	/*DIP0*/
	if (P_DIP1_SW_READ() == 1){
		/*DIP0信号消抖*/
		s_Dip1FilterDn_Cnt = 0;
		s_Dip1FilterEn_Cnt++;
		if (s_Dip1FilterEn_Cnt > C_SWFILTER){
			s_Dip1FilterEn_Cnt = C_SWFILTER;
			g_Dip_SW_sta |= DIP1_SW_STA;
		}
	}
	else{
		s_Dip1FilterEn_Cnt = 0;
		s_Dip1FilterDn_Cnt++;
		if (s_Dip1FilterDn_Cnt > C_SWFILTER){
			s_Dip1FilterDn_Cnt = C_SWFILTER;
			g_Dip_SW_sta &= ~DIP1_SW_STA;
		}
	}
	
	/*DIP1*/
	if (P_DIP2_SW_READ() == 1){
		/*DIP1信号消抖*/
		s_Dip2FilterDn_Cnt = 0;
		s_Dip2FilterEn_Cnt++;
		if (s_Dip2FilterEn_Cnt > C_SWFILTER){
			s_Dip2FilterEn_Cnt = C_SWFILTER;
			g_Dip_SW_sta |= DIP2_SW_STA;
		}
	}
	else{
		s_Dip2FilterEn_Cnt = 0;
		s_Dip2FilterDn_Cnt++;
		if (s_Dip2FilterDn_Cnt > C_SWFILTER){
			s_Dip2FilterDn_Cnt = C_SWFILTER;
			g_Dip_SW_sta &= ~DIP2_SW_STA;
		}
	}	
  
}




