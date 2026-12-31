/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2021
File name	: api_key.h
Author	 	: 黄小岩
Version	 	: V0.0
Created Date	：2021/02/05
Function 	: 读取按键键值
Description	: none
***************************************************************************/

/*Define to prevent recursive inclusion---------------------*/
#ifndef _API_KEY_H_
#define _API_KEY_H_

/*include---------------------------------------------------*/
#include <datatype.h>
//#include <dataconfig.h>

/*----------------------------------------------------------*/

/*define----------------------------------------------------*/

/*define.typedef-------------------------------*/
/*------按键值------*/
typedef enum
{
	KEYVALUE_NOTHING = 0,  //无按键按下
	KEYVALUE_CF,	//CF按键按下
	KEYVALUE_RO,	//RO按键按下
	KEYVALUE_SET,	//SET按键按下
	KEYVALUE_WIFI,	//WIIF按键按下	
	KEYVALUE_ROCF,	//RO+CF按键同时按下
	KEYVALUE_WIFISET,	//RO+CF按键同时按下	
}KEY_VALUE_T;

/*Function declare------------------------------------------*/
KEY_VALUE_T GetkeyValue_fun(void) ;		//返回按键值
//KEY_VALUE_T GetKeyCode_Touch_fun(void);	//传送触摸按键值.4key

/*----------------------------------------------------------*/

#endif
