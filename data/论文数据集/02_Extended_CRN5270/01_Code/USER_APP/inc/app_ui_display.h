/*************************************************
Copyright: chipsun 2020
File name: ui_display.h
brief ½çÃæÏÔÊ¾
Author: 
Version: V00
Description:

Others:
Log:20200611 ³õ°æ
*************************************************/
#ifndef UI_DISPLAY_H
#define UI_DISPLAY_H

/*include--------------------------------------*/
#include "..\USER_HALL\inc\api_led.h"

/*define---------------------------------------*/
/*ÉÏµç*/
//#define ALL_BLUE_ON (BIT0|BIT2|BIT4|BIT6)        //È«À¶
//#define ALL_PURPLE_ON (0x7d)                     //È«»Æ
//#define ALL_RED_ON  (BIT0|BIT3|BIT5|BIT6)        //È«ºì

/*¹ÊÕÏµÆ*/
//#define ERR_CFROTDS_RED_ON (BIT3|BIT5|BIT7)      //Â©Ë®
//#define ERR_CFRO_RED_ON (BIT3|BIT5)              //±Ã³¬Ê±
//#define ERR_CFRO_PURPLE_ON (BIT2|BIT3|BIT4|BIT5) //±ÃÆµ·±
//#define ERR_CFTDS_RED_ON (BIT3|BIT7)             //µÍÎÂ

/*Groble variable------------------------------*/
extern xdata uint8_t WIFI_LED_Staus;  //WiFiµÆ×´Ì¬
extern xdata uint16_t wifi_off;       //wifiÏ¨Ãð
extern  xdata uint16_t  g_SleepTime;  //Ë¯Ãß¼ÆÊ±

extern bit g_F_PWOER_3S;
extern bit g_F_Sleep ;              //ÁúÍ·Ë¯Ãß
/*function-------------------------------------*/
void LED_Display_mainloop(void);

extern void Time_500ms_Cnt(void);



#endif


