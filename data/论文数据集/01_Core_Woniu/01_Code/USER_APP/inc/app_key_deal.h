/*************************************************
Copyright: 
File name: key_operator.h
Author: 
Version: V00
Description:按键处理函数

Others:
Log:20200611 初版
*************************************************/
#ifndef KEY_OPERATOR_H
#define KEY_OPERATOR_H

/*include----------------------------------------*/
#include "api_key.h"
/*define-----------------------------------------*/
/*按键码定义*/

/*复位滤芯选择*/
enum{
	RESET_NONE = 0,      //没有复位滤芯
	RESET_CF,            //复位CF滤芯选择          
	RESET_RO,           //复位MRO滤芯选择	
};

/*滤芯复位类型*/
enum{
	C_RST_ALL_FILTER = 0XFF, //复位全部滤芯
	C_RST_CF_FILTER = 0X03, //复位CF滤芯
	C_RST_RO_FILTER = 0X0C, //复位RO滤芯
};

///*厂测显示步骤*/
//#define C_FACTORY_EN_VALUE  0XE5

/*globle variable--------------------------------*/
extern uint8_t g_Reset_Opt;      //复位功能
extern uint8_t g_KeyType;         //按键类型
extern uint8_t g_RstFilter_cmd;   //复位指令

/*function---------------------------------------*/
void key_operator_mainloop(void);

#endif


