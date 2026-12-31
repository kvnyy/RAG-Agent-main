/**************************************************************************
Copyright	: 
File name	: api_key.h
Author	 	: 
Version	 	: V0.0
Created Date	：2023/11/17
Function 	: 读取按键键值
Description	: none
***************************************************************************/

/*Define to prevent recursive inclusion---------------------*/
#ifndef _API_KEY_H_
#define _API_KEY_H_

#ifdef __cplusplus
extern "C" {
#endif

/*include---------------------------------------------------*/
#include "bf7807amxx_hal.h"
#include "bf7807amxx_it.h"
#include "bf7807amxx_init.h"
#include <string.h>
#include "datatype.h"

/*----------------------------------------------------------*/

/*define----------------------------------------------------*/

/*define.typedef-------------------------------*/
/*------按键值------*/
typedef enum
{
	KEYVALUE_NOTHING = 0,  //无按键按下
	KEYVALUE_RST,	//复位按键按下
	KEYVALUE_OPT,	//选择按键按下
	KEYVALUE_MUX,	//复合按键按下
}KEY_VALUE_T;

/*Function declare------------------------------------------*/
KEY_VALUE_T GetkeyValue_fun(void) ;		//返回按键值
//KEY_VALUE_T GetKeyCode_Touch_fun(void);	//传送触摸按键值.4key

/*----------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

#endif
