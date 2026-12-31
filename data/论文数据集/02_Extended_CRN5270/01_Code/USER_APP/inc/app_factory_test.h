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
#ifndef APP_FACTORY_TEST_H
#define APP_FACTORY_TEST_H

/*include--------------------------------------*/

/*define---------------------------------------*/
enum{
	C_FACTEST_STP0 = 0,     //灯显
	C_FACTEST_STP1,         //版本号
	C_FACTEST_STP2,         //龙头串口测试
	C_FACTEST_STP3,         //WiFi串口测试
	C_FACTEST_STP4,         //TDS检测
	C_FACTEST_STP5,         //流量检测
	C_FACTEST_STP6,         //等待按键操作	
	C_FACTEST_STP7,         //K1按键操作
	C_FACTEST_STP8,         //K2按键操作
	C_FACTEST_STP9,         //K3按键操作
	C_FACTEST_STP10,        //K4按键操作	
	C_FACTEST_STP11,       //高压开关操作		
};
/*TDS检测OK标志位*/
enum{
	C_TDSOUT_TEMP_OK = 0X01, 
	C_TDSOUT_VAL_OK = 0X02,
	C_TDSIN_TEMP_OK = 0X04, 
	C_TDSIN_VAL_OK = 0X08,
	C_WATAD_VAL_OK = 0X10,  	
};
#define C_TDSCHK_OK  0X1F 

/*TDS相关常量*/
#define C_TDSTEM_VAL        33       
#define C_TDSTEMP_MIN_VAL   (C_TDSTEM_VAL - 2)
#define C_TDSTEMP_MAX_VAL   (C_TDSTEM_VAL + 2)

#define C_TDS_MIN_VAL       55
#define C_TDS_MAX_VAL       65

/*流量常数相关*/
#define C_PURPULSE_H        50
#define C_PURPULSE_MAX      110
#define C_PURPULSE_MIN      90

#define C_CLENPULSE_H        10
#define C_CLENPULSE_MAX      24
#define C_CLENPULSE_MIN      16

/*漏水保护的AD值*/
#define C_WATERAD_H         3072
#define C_WATERAD_MAX       3288
#define C_WATERAD_MIN       2856

/*Groble variable------------------------------*/
extern xdata uint8_t g_Autufactory_step;  //WiFi灯状态
extern xdata uint8_t g_test_tds_chk;   //tds测试

extern bit g_factory_en_f;       //进入厂测使能
extern bit g_fac_uart_ok_f;      //厂测小板的串口OK
extern bit g_factap_uart_ok_f;   //龙头的串口OK
extern bit g_facwifi_uart_ok_f;   //wifi的串口OK
extern bit g_facK1_opt_f;           //K1按键操作
extern bit g_facK2_opt_f;           //K2按键操作
extern bit g_facK3_opt_f;           //K1按键操作
extern bit g_facK4_opt_f;           //K1按键操作
/*function-------------------------------------*/
void Factory_deal_MainloopFun(void);
void Factory_Enter_fun(void);

#endif


