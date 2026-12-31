/*************************************************
Copyright: chipsun 2020
File name: drv_led_gpio.h
Author: 
Version: V00
Description:RO±ÃºÍ·§IO¿ÚµÄ³õÊ¼»¯

Others:
Log:20200611 ³õ°æ
*************************************************/
#ifndef DRV_LED_IO_H
#define DRV_LED_IO_H

/*include---------------------------------------------------*/
#include <dataconfig.h>
#include <datatype.h>
/*define----------------------------------------------------*/
/*ÂËÐ¾ÊÙÃüÖ¸Ê¾µÆ*/
#define P_LED_WIFI_B PH1         //wifiµÆÀ¶É«
#define P_LED_WIFI_B_ON (P_LED_WIFI_B = 0)    //ÂËÐ¾wifi.BµÆ¿ª
#define P_LED_WIFI_B_OFF (P_LED_WIFI_B = 1)   //ÂËÐ¾WIFI.BµÆ¹Ø
#define P_LED_WIFI_B_BIT	BIT1              //ÂËÐ¾WIFI.BµÆ¿Ú

#define P_LED_CF_B PE0                   //ÂËÐ¾CF.BµÆ
#define P_LED_CF_B_ON (P_LED_CF_B = 0)    //ÂËÐ¾CF.BµÆ¿ª
#define P_LED_CF_B_OFF (P_LED_CF_B = 1)   //ÂËÐ¾CF.BµÆ¹Ø
#define P_LED_CF_B_BIT	BIT0              //ÂËÐ¾CF.BµÆ¿Ú

#define P_LED_CF_G PE1                  //ÂËÐ¾CF.GµÆ
#define P_LED_CF_G_ON (P_LED_CF_G = 0)   //ÂËÐ¾CF.GµÆ¿ª
#define P_LED_CF_G_OFF (P_LED_CF_G = 1)  //ÂËÐ¾CF.GµÆ¹Ø
#define P_LED_CF_G_BIT	BIT1            //ÂËÐ¾CF.GµÆ¿Ú

#define P_LED_CF_R PE2           				//ÂËÐ¾CF.RµÆ
#define P_LED_CF_R_ON (P_LED_CF_R = 0)   //ÂËÐ¾CF.RµÆ¿ª
#define P_LED_CF_R_OFF (P_LED_CF_R = 1)  //ÂËÐ¾CF.RµÆ¹Ø
#define P_LED_CF_R_BIT	BIT2      			//ÂËÐ¾CF.RµÆ¿Ú

#define P_LED_RO_B PC1           				//ÂËÐ¾RO.BµÆ
#define P_LED_RO_B_ON (P_LED_RO_B = 0)    //ÂËÐ¾RO.BµÆ¿ª
#define P_LED_RO_B_OFF (P_LED_RO_B = 1)   //ÂËÐ¾RO.BµÆ¹Ø
#define P_LED_RO_B_BIT	BIT1      			//ÂËÐ¾RO.BµÆ¿Ú

#define P_LED_RO_G PC2                 //ÂËÐ¾RO.GµÆ
#define P_LED_RO_G_ON (P_LED_RO_G = 0)   //ÂËÐ¾RO.GµÆ¿ª
#define P_LED_RO_G_OFF (P_LED_RO_G = 1)  //ÂËÐ¾RO.GµÆ¹Ø
#define P_LED_RO_G_BIT	BIT2           //ÂËÐ¾RO.GµÆ¿Ú

#define P_LED_RO_R PC3                 //ÂËÐ¾RO.RµÆ
#define P_LED_RO_R_ON (P_LED_RO_R = 0)   //ÂËÐ¾RO.RµÆ¿ª
#define P_LED_RO_R_OFF (P_LED_RO_R = 1)  //ÂËÐ¾RO.RµÆ¹Ø
#define P_LED_RO_R_BIT	BIT3           //ÂËÐ¾RO.RµÆ¿Ú

#define P_LED_ERR_B PG2           				//SET.BµÆ
#define P_LED_ERR_B_ON (P_LED_ERR_B = 0)    //SET.BµÆ¿ª
#define P_LED_ERR_B_OFF (P_LED_ERR_B = 1)   //SET.BµÆ¹Ø
#define P_LED_ERR_B_BIT	BIT2      			//SET.BµÆ¿Ú

#define P_LED_ERR_G PG3                 //SET.GµÆ
#define P_LED_ERR_G_ON (P_LED_ERR_G = 0)   //SET.GµÆ¿ª
#define P_LED_ERR_G_OFF (P_LED_ERR_G = 1)  //SET.GµÆ¹Ø
#define P_LED_ERR_G_BIT	BIT3           //SET.GµÆ¿Ú

#define P_LED_ERR_R PH0                 //SET.RµÆ
#define P_LED_ERR_R_ON (P_LED_ERR_R = 0)   //SET.RµÆ¿ª
#define P_LED_ERR_R_OFF (P_LED_ERR_R = 1)  //SET.RµÆ¹Ø
#define P_LED_ERR_R_BIT	BIT0           //SET.RµÆ¿Ú

#define P_LED_WATER_B PC0                  //ÖÆË®µÆÀ¶É«
#define P_LED_WATER_B_ON (P_LED_WATER_B = 0)   //ÖÆË®µÆ¿ª
#define P_LED_WATER_B_OFF (P_LED_WATER_B = 1)  //ÖÆË®µÆ¹Ø
#define P_LED_WATER_B_BIT	BIT0             //ÖÆË®µÆ¿Ú
/*function--------------------------------------------------*/
void Led_io_init(void);


#endif

