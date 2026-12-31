/*************************************************
Copyright: chipsun 2020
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
#include "..\USER_HALL\inc\api_key.h"
/*define-----------------------------------------*/
/*按键码定义*/

/*复位滤芯选择*/
enum{
	RESET_NONE = 0,      //没有复位滤芯
	RESET_CF,            //复位CF滤芯选择          
	RESET_RO,           //复位MRO滤芯选择
	RESET_CB,           //复位CB滤芯选择	
};

/*滤芯复位类型*/
enum{
	C_RST_ALL_FILTER = 0XFF, //复位全部滤芯
	C_RST_CF_FILTER = 0X03, //复位CF滤芯
	C_RST_RO_FILTER = 0X0C, //复位RO滤芯
	C_RST_CB_FILTER = 0X30,	//复位CB滤芯
};

/*按键状态*/
enum{
	SHIELDPROTECT_OK = 0X01,       //屏蔽和开启超时保护
	FACTORYSET_OK = 0X02,          //恢复出厂模式
	SHIELDFREQONOFF_OK = 0X04,     //屏蔽和开启泵频繁启停保护
	SKIPWASH_OK = 0X08,            //跳过冲洗OK
	SHIELDHOLYCLR_OK = 0X10,       //屏蔽和开启回流冲洗
	SHIELDNOUSERCLR_OK = 0X20,     //屏蔽和开启简易鲜活水
	
};

/*globle variable--------------------------------*/
extern xdata uint8_t g_Reset_Opt;      //复位功能
extern xdata uint8_t g_KeyType;         //按键类型
extern xdata uint8_t g_RstFilter_cmd;   //复位指令
extern xdata uint8_t g_keyACCcmd;       //按键操作寿命加速指令
/*厂测显示*/
extern xdata uint8_t g_Factory_en;    //进厂测使能
extern xdata uint8_t g_Factory_step;  //厂测显示步骤

/*function---------------------------------------*/
void key_operator_mainloop(void);

#endif


