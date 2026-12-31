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

/*include---------------------------------------*/
#include <dataconfig.h>
#include <datatype.h>
#include "..\MCU_DRV\inc\drv_led_gpio.h"
#include "..\MCU_DRV\inc\drv_tap.h"

/*define----------------------------------------*/
/**/
typedef union{
	struct{
		uint8_t b_Led_cfb:1;     //bit0
		uint8_t b_Led_cfg:1;     //bit1
		uint8_t b_Led_cfr:1;     //bit2
		uint8_t b_1_res1:1;      //bit3
		uint8_t b_Led_rob:1;     //bit4
		uint8_t b_Led_rog:1;	   //bit5	
		uint8_t b_led_ror:1;     //bit6
		uint8_t b_1_res2:1;	     //bit7
	}bits;
	uint8_t byte;	
}LED_DISP1_T; 
/**/
typedef union{
	struct{
		uint8_t b_Led_erb:1;     //bit0
		uint8_t b_Led_erg:1;     //bit1
		uint8_t b_Led_err:1;     //bit2
		uint8_t b_2_res1:1;      //bit3
		uint8_t b_Led_wat:1;     //bit4
		uint8_t b_Led_wifi:1;	   //bit5	
		uint8_t b_2_res4:1;     //bit6
		uint8_t b_2_res5:1;	     //bit7
	}bits;
	uint8_t byte;	
}LED_DISP2_T; 

/**/
typedef union{
	struct{
		uint8_t b_tapled_b:1;     //bit0
		uint8_t b_tapled_g:1;     //bit1
		uint8_t b_tapled_r:1;     //bit2
		uint8_t b_tapled_r1:1;      //bit3
		uint8_t b_tapled_r2:1;     //bit4
		uint8_t b_tapled_r3:1;	   //bit5	
		uint8_t b_tapled_r4:1;     //bit6
		uint8_t b_tapled_r5:1;	     //bit7
	}bits;
	uint8_t byte;	
}TAP_DISP_T;

/*globle variable-------------------------------*/
extern xdata LED_DISP1_T g_LEDdis_1;  //显示板上的灯
extern xdata LED_DISP2_T g_LEDdis_2;  //显示板上的灯
extern xdata TAP_DISP_T g_LEDdis_Tap; //龙头板上的灯

/*function--------------------------------------*/
void LED_Drv_Out_fun(void);
void LED_Taps_Drv(void);
#endif

