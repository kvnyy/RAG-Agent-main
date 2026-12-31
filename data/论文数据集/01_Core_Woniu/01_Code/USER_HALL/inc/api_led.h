/*************************************************
Copyright: chipsun 2020
File name: api_led.h
Author: 
Version: V00
Description:LED灯扫描驱动

Others:
Log:20201130 初版
*************************************************/
#ifndef _API_LED_H_
#define _API_LED_H_

#ifdef __cplusplus
extern "C" {
#endif

/*include---------------------------------------*/
#include <datatype.h>
#include "drv_gpio.h"
/*define----------------------------------------*/

typedef union{
	uint8_t ledbyte;
	struct{
		uint8_t b_Led_watb : 1;
		uint8_t b_Led_watr : 1;
		uint8_t b_Led_cfb : 1;
		uint8_t b_Led_cfr : 1;
		uint8_t b_Led_rob : 1;
		uint8_t b_Led_ror : 1;
		uint8_t b_led_errb : 1;
		uint8_t b_led_errr : 1;
	}ledbits;
}LEDdis_T;

/*龙头显示控制*/
enum{
	C_TAP_DISOFF = 0,    //龙头灯关闭
	C_TAP_DISORG,        //龙头显示橙灯
  C_TAP_DISBLUE,       //龙头显示蓝灯	
};
/*globle variable-------------------------------*/
extern LEDdis_T g_LEDdis_1;		//灯显示变量
extern uint8_t g_tap_disctl;  //龙头显示控制指令 

/*function--------------------------------------*/
void LED_Drv_Out_fun(void);
void TAP_Dis_drv_fun(void);

/*----------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

#endif

