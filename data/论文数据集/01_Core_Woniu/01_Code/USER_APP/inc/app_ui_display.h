/*************************************************
Copyright: chipsun 2020
File name: ui_display.h
brief 界面显示
Author: 
Version: V00
Description:

Others:
Log:20200611 初版
*************************************************/
#ifndef UI_DISPLAY_H
#define UI_DISPLAY_H

/*include--------------------------------------*/
#include "..\USER_HALL\inc\api_led.h"

/*define---------------------------------------*/
#define WITETOIDLE_TIME    (600) //从制水到待机的显示时间1分钟

/*上电*/
//#define ALL_BLUE_ON (BIT0|BIT2|BIT4|BIT6)        //全蓝
//#define ALL_PURPLE_ON (0x7d)                     //全黄
//#define ALL_RED_ON  (BIT0|BIT3|BIT5|BIT6)        //全红

/*故障灯*/
//#define ERR_CFROTDS_RED_ON (BIT3|BIT5|BIT7)      //漏水
//#define ERR_CFRO_RED_ON (BIT3|BIT5)              //泵超时
//#define ERR_CFRO_PURPLE_ON (BIT2|BIT3|BIT4|BIT5) //泵频繁
//#define ERR_CFTDS_RED_ON (BIT3|BIT7)             //低温
/*globle variable------------------------------*/                           
extern uint16_t g_IDLdelay_Time;     //待机时间


/*function-------------------------------------*/
void LED_Display_mainloop(void);
void Idle_time_mainloop(void);




#endif


