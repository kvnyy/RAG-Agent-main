/*************************************************
Copyright: chipsun 2021
File name: wifi_app.h
Author: 
Version: V00
Description:wifi的应用

Others:
Log:20200611 初版
*************************************************/
#ifndef WIFI_APP_H
#define WIFI_APP_H
/*include---------------------------------------*/
#include <dataconfig.h>
#include <datatype.h>

/*define----------------------------------------*/
/**/
#define C_WIFICFG_DELYT     333  //15MS时基，延时5S

/*冲洗状态*/ 

/*wifi使用的标志位*/
typedef union
{
	uint8_t bytes;
	struct{
		uint8_t b_NouseClr_f : 1;   //bit0 简易鲜活水开关  
		uint8_t b_HolyClrKey_f : 1; //bit1 鲜活水开关 
		uint8_t b_WifiBreak_f : 1;  //bit2 断水标志位
		uint8_t b_WifiHand_Clr : 1; //bit3 一键冲洗开关
		uint8_t b_WifiF1RST_U :1;  //bit4 WIFI上报F1复位 CF复位
		uint8_t b_WifiF2RST_U :1;  //bit5 WIFI上报F2复位 RO复位
		uint8_t b_Wifi_SendALL :1; //bit6 上报所有状态标志
		uint8_t b_Server_7 :1;  //bit7		
	}bits;
}WIFIAPP_Flag_T;

/*wifi冲洗状态使用的标志位*/
typedef union
{
	uint8_t bytes;
	struct{
		uint8_t b_flash_first : 1;   //bit0 首次冲洗标志  
		uint8_t b_flash_holyclr : 1; //bit1 鲜活水冲洗（零陈水标志）
		uint8_t b_flash_nouseclr : 1;  //bit2 简易鲜活水（）
		uint8_t b_flash_pccclr : 1;  //bit3 PCC复位冲洗
		uint8_t b_flash_roclr :1;  //bit4 RO复位冲洗
		uint8_t b_serv1 :1;  //bit5 预留
		uint8_t b_serv2 :1; //bit6  预留
		uint8_t b_serv3 :1;  //bit7	预留	
	}bits;
}WIFIFLASH_Flag_T;

/*wifi冲洗状态使用的标志位*/
typedef union
{
	uint8_t bytes;
	struct{
		uint8_t b_keyclr_app_f : 1;   //bit0 首次冲洗标志  
		uint8_t b_serv1 :7;  //bit7 预留
	}bits;
}WIFIUSE_Flag_T;

/*globle variable-------------------------------*/
extern xdata WIFIAPP_Flag_T g_WIFIAPP_f;  //WIFIapp使用的标志位
extern xdata WIFIFLASH_Flag_T g_WIFIFLASH_f; //WiFi上报冲洗状态的锁存位
//extern xdata uint16_t g_WifiCfg_delay; //配网延时5S计时
extern xdata WIFIUSE_Flag_T g_WIFIUse_flag;//wifi使用的标志位

extern xdata uint8_t g_WifiFlash_Sta;  //冲洗状态
/*globle bit------------------------------------*/            

/*extern function-------------------------------*/
void Uart_WIFI_Mainloop(void);
//void Uart_SendTime_Clr(void);

#endif





