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
#include <datatype.h>

/*define----------------------------------------*/
/**/
#define C_WIFICFG_DELYT     333  //15MS时基，延时5S

/*升级步骤*/
enum{
	C_OTAUPCODE_NONE = 0,  //
	C_OTAUPCODE_STAR,      //接收到升级信号
	C_OTAUPCODE_READ,      //升级准备好了
};

/*wifi使用的标志位*/
typedef union
{
	uint8_t bytes;
	struct{
		uint8_t b_WifiF1RST_U :1;  //bit0 WIFI上报F1复位 CF复位
		uint8_t b_WifiF2RST_U :1;  //bit1 WIFI上报F2复位 RO复位
		uint8_t b_Wifi_SendALL :1; //bit2 上报所有状态标志
		uint8_t b_Wifi_cmd_clropen : 1;//bit3 执行手动冲洗
		uint8_t b_Wifi_cmd_clrclose : 1;//bit3 冲洗指令关闭
//    uint8_t b_WIFI_shield_leddis : 1; 		
		uint8_t b_Server_7 : 3;  //bit7		
	}bits;
}WIFIAPP_Flag_T;


/*globle variable-------------------------------*/
extern WIFIAPP_Flag_T g_WIFIAPP_f;  //WIFIapp使用的标志位

extern uint8_t g_Mcuotaup_step;  //升级步骤
/*globle bit------------------------------------*/            

/*extern function-------------------------------*/
void Uart_WIFI_Init(void);
void Uart_WIFI_Mainloop(void);
//void Uart_SendTime_Clr(void);

#endif





