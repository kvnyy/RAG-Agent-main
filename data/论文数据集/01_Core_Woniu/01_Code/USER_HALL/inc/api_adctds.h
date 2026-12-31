/*
* @file api_adctds.h 
* @brief 包含单片机AD的一些初始化和配置
* @version V1.0
* @author 
* @date 
*/
#ifndef API_ADCTDS_H
#define API_ADCTDS_H

#ifdef __cplusplus
extern "C" {
#endif

/*Include--------------------------------------------------------------------*/
#include "drv_adc.h"

/*define---------------------------------------------------------------------*/


enum{
	C_TDSERR_CHKNONE = 0X00,     //
	C_TDSIN_ERREN = 0X01,        //TDSIN的故障检测使能，必须是制水检测之后才能使能故障检测
	C_TDSOUT_ERREN = 0X02,       //TDSOUT的故障检测使能，必须是制水检测之后才能使能故障检测
};
/*globle variable------------------------------------------------------------*/
extern uint8_t g_TDSErrChk_en; //tds故障检测使能变量

/*globle function------------------------------------------------------------*/
/**
*@ Description:TDS_ad_scan_mainloop:主函数4ms循环扫描程序
* @param req - none
* @param ind - none.
* @return none
*/
void TDS_ad_scan_mainloop(void);

/**
*@ Description:Get_Temperature_10bitAD:主函数4ms循环扫描程序
* @param req - channel
               0:返回进水TDS值温度AD值
							 1:返回出水TDS值温度AD值
* @param ind - none.
* @return 对应TDS的温度值
*/
uint16_t Get_Temperature_10bitAD(uint8_t channel);

/**
*@ Description:Get_Temperature_10bitAD:主函数4ms循环扫描程序
* @param req - channel
               0:返回进水TDS值AD值
							 1:返回出水TDS值AD值
* @param ind - none.
* @return 对应TDS的AD值
*/
uint16_t Get_TDS_10bitAD_20us(uint8_t channel);

/**
*@ Description:Get_WaterLeak_12bitAD:主函数4ms循环扫描程序
* @param req - none
* @param ind - none.
* @return 漏水的AD值
*/
uint16_t Get_WaterLeak_12bitAD(void);

/*----------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

#endif






