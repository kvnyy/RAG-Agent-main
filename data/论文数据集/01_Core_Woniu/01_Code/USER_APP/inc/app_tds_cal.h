/*************************************************
Copyright: chipsun 2020
File name: tds_cal.h
Author: 
Version: V00
Description:tds对应的状态计算

Others:
Log:20200611 初版
*************************************************/
#ifndef APP_TDS_CAL_H
#define APP_TDS_CAL_H

/*include --------------------------------------*/
#include "app_tds_capture.h"

/*define ---------------------------------------*/
/*TDS显示状态*/
enum
{
	WATERQUALITY_BAD = 0,    //差    
  WATERQUALITY_GOOD,	     //良
	WATERQUALITY_EXCELLENT,  //优
};
/*TDS  临界值*/
enum
{
	C_TDSTHRESHOLD_H = 100,
	C_TDSTHRESHOLD_L = 150,
};

/*define----------------------------------------*/
//*工作标志位*/
typedef union{
	uint8_t tds_usr_flag;
	struct{
		uint8_t g_TdsIn_dis_f : 1;
		uint8_t s_TdsSave_bit_f : 1;
		uint8_t s_poweron_f : 1;
		uint8_t s_Wateroff_f : 1;
		uint8_t g_reserve4 : 4;
	}bits;
}TDS_USR_FLAG_T;

/*globle variable------------------------------*/
extern TDS_Param_t TDSIN_Param;
extern TDS_Param_t TDSOUT_Param;
extern uint16_t g_TDSOUT_Last;//TDS出水过滤阀值
extern uint16_t g_TdsOut_Dis;//用于显示的TDS值 
extern uint16_t g_TdsOutLast_dis;//用于处理从龙头冲洗转到制水时TDS显示

/*原水显示缓存*/
extern uint16_t g_TdsIn_Dis; //原水显示 
extern TDS_USR_FLAG_T g_TdsUsr_flag;     //
/*function-------------------------------------*/
void TDS_cal_mainloop(void);

#endif



