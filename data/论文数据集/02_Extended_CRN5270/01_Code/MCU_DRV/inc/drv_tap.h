/*************************************************
Copyright: chipsun 2020
File name: tap_led_gpio.h
Author: 
Version: V00
Description:龙头灯初始化

Others:
Log:20200611 初版
*************************************************/
#ifndef DRV_TAP_IO_H
#define DRV_TAP_IO_H

/*include---------------------------------------------------*/
#include <dataconfig.h>
#include <datatype.h>
/*define----------------------------------------------------*/
/*龙头信号*/
#define P_LED_TAP_B  PH5    //龙头蓝灯
#define P_LED_TAP_B_ON (P_LED_TAP_B = 1)   //龙头蓝灯开
#define P_LED_TAP_B_OFF (P_LED_TAP_B = 0)  //龙头蓝灯关
#define P_LED_TAP_B_BIT	BIT5              //龙头蓝灯

#define P_LED_TAP_Y  PH4    //龙头蓝灯
#define P_LED_TAP_Y_ON (P_LED_TAP_Y = 1)   //龙头黄灯开
#define P_LED_TAP_Y_OFF (P_LED_TAP_Y = 0)  //龙头黄灯关
#define P_LED_TAP_Y_BIT	BIT4              //龙头黄灯

#define P_LED_TAP_R  PH2    //龙头红灯
#define P_LED_TAP_R_ON (P_LED_TAP_R = 1)   //龙头红灯开
#define P_LED_TAP_R_OFF (P_LED_TAP_R = 0)  //龙头红灯关
#define P_LED_TAP_R_BIT	BIT2              //龙头红灯


/*function--------------------------------------------------*/
void tap_io_init(void);
#endif

