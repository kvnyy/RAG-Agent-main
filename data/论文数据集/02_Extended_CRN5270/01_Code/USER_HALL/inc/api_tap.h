/*************************************************
Copyright: chipsun 2020
File name: api_tap.h
Author: 
Version: V00
Description:龙头灯驱动

Others:
Log:20201130 初版
*************************************************/
#ifndef _API_TAP_H_
#define _API_TAP_H_

/*include---------------------------------------*/
#include <dataconfig.h>
#include <datatype.h>
#include "..\MCU_DRV\inc\drv_tap.h"

/*define----------------------------------------*/
/*龙头显示灯色*/
enum{
	C_TAPLED_NONE = 0,   //龙头灯不显示
	C_TAPLED_Y,          //龙头灯显示黄色
	C_TAPLED_W,          //龙头灯显示白色
};


//extern xdata CS_8Bit_Type g_LEDdis_CB;	//led_cb bits包括灯环
//#define b_Led_cbb		g_LEDdis_CB.bits.b0	//led.cbb
//#define b_Led_cbg		g_LEDdis_CB.bits.b1	//led.cbg
//#define b_Led_cbr		g_LEDdis_CB.bits.b2	//led.cbr
//#define b_Led_res1	 g_LEDdis_CB.bits.b3	//预留1
//#define b_Led_blu1	 g_LEDdis_CB.bits.b4	//led.blu1
//#define b_led_yell1  g_LEDdis_CB.bits.b5	//led.yell1
//#define b_led_red1   g_LEDdis_CB.bits.b6 //led.red1
//#define b_Led_res2	 g_LEDdis_CB.bits.b7	//预留2

/*globle variable-------------------------------*/
extern xdata uint8_t g_tapled_dis;  //龙头灯显示颜色

/*function--------------------------------------*/
void TapHall_check_mainloop(void);
void TapHall_led_drv(void);

void TapJd_41_led_drv(void);
#endif

