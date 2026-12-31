/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2021
File name	: api_key.c
Author	 	: 黄小岩
Version	 	: V0.0
Created Date	：2021/02/05
Function 	: 读取按键键值
Description	: none
***************************************************************************/
/*-------------------------------------------------------------------------/
Version Record:
Update List:	V0.0 2021/02/05 (黄小岩)
1.初始模板版本创建.
2.获取触摸库的按键码,处理好有效键值,返回给上层.
**------------------------------------------------------------------------*/

/*include---------------------------------------------------*/
#include "..\USER_HALL\inc\api_key.h"
#include "Config.h"
//#include "..\USER_APP\inc\app_ui_display.h"
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/

/*define.typedef-------------------------------*/
/*------触摸通道对应按键值列表------*/
#define NK 	0x00000000			//no key
//** keys_flag_l **/
#define TK00	0x00000001			//SNS00
#define TK01	0x00000002			//SNS01
#define TK02	0x00000004			//SNS02
#define TK03	0x00000008			//SNS03
#define TK04	0x00000010			//SNS04
#define TK05	0x00000020			//SNS05
#define TK06	0x00000040			//SNS06
#define TK07	0x00000080			//SNS07
#define TK08	0x00000100			//SNS08
#define TK09	0x00000200			//SNS09
#define TK10	0x00000400			//SNS10
#define TK11	0x00000800			//SNS11
#define TK12	0x00001000			//SNS12
#define TK13	0x00002000			//SNS13
#define TK14	0x00004000			//SNS14
#define TK15	0x00008000			//SNS15
#define TK16	0x00010000			//SNS16
#define TK17	0x00020000			//SNS17
#define TK18	0x00040000			//SNS18
#define TK19	0x00080000			//SNS19
#define TK20	0x00100000			//SNS20
#define TK21	0x00200000			//SNS21
#define TK22	0x00400000			//SNS22
#define TK23	0x00800000			//SNS23
#define TK24	0x01000000			//SNS24
#define TK25	0x02000000			//SNS25
#define TK26	0x04000000			//SNS26
#define TK27	0x08000000			//SNS27
#define TK28	0x10000000			//SNS28
#define TK29	0x20000000			//SNS29
#define TK30	0x40000000			//SNS30
#define TK31	0x80000000			//SNS31

//** keys_flag_h **/
#define TK32	0x00000001			//SNS32
#define TK33	0x00000002			//SNS33
#define TK34	0x00000004			//SNS34
#define TK35	0x00000008			//SNS35
#define TK36	0x00000010			//SNS36
#define TK37	0x00000020			//SNS37
#define TK38	0x00000040			//SNS38
#define TK39	0x00000080			//SNS39
#define TK40	0x00000100			//SNS40
#define TK41	0x00000200			//SNS41
#define TK42	0x00000400			//SNS42
#define TK43	0x00000800			//SNS43
#define TK44	0x00001000			//SNS44
#define TK45	0x00002000			//SNS45
#define TK46	0x00004000			//SNS46
#define TK47	0x00008000			//SNS47

#define TOUCH_KEY_CF		TK47 		//tkey.CF
#define TOUCH_KEY_RO		TK06		//tkey.RO
#define TOUCH_KEY_SET		TK20		//tkey.RO
#define TOUCH_KEY_WIFI	TK21		//tkey.RO

#define KEY_DN_NULL		0X00		//key_dn.null
#define KEY_DN_SET		0x01		//key_dn.CB
#define KEY_DN_CF		0x02		//key_dn.CF
#define KEY_DN_RO		0x04		//key_dn.RO
#define KEY_DN_WIFI		0x08		//key_dn.RO
#define KEY_DN_CFRO  (KEY_DN_CF + KEY_DN_RO) //key_dn.CFRO
#define KEY_DN_WIFISET  (KEY_DN_SET + KEY_DN_WIFI) //key_dn.WIFISET
/*Function declare------------------------------------------*/

/*Function--------------------------------------------------*/
/*----------Start of program code----------*/

//==============================================================================//
/*
*@Function	: GetkeyValue_fun
*@Description	: 返回按键值
*@param in	: none
*@param		: none
*@return	: [KeyValue_tmp]:按键值
*/
//==============================================================================//
//KEY_VALUE_T GetkeyValue_fun(void) 
//{
//	xdata KEY_VALUE_T KeyValue_tmp;
//	KeyValue_tmp = GetKeyCode_Touch_fun();
//	
//	return KeyValue_tmp;		//返回.按键值
//}
//==============================================================================//
/*
*@Function	: GetKeyCode_Touch_fun
*@Description	: 传送触摸按键值.4key
*@param in	: none
*@param		: none
*@return	: [KeyValue_tmp]:按键值
*/
//==============================================================================//
KEY_VALUE_T GetkeyValue_fun(void)
{
	xdata KEY_VALUE_T KeyValue_tmp;
	xdata uint8_t Keyvalue_Buffer;
	
	Keyvalue_Buffer = 0;
	/*------读取触摸按键.高区------*/
	if (keys_flag_h & TOUCH_KEY_CF)
	{
		Keyvalue_Buffer |= KEY_DN_CF;
	}	
	/*------读取触摸按键.低区------*/
	if (keys_flag_l & TOUCH_KEY_RO) 
	{
		Keyvalue_Buffer |= KEY_DN_RO; 
	}
	
	if (keys_flag_l & TOUCH_KEY_WIFI)   
	{
		Keyvalue_Buffer |= KEY_DN_WIFI;
	}
	
	if (keys_flag_l & TOUCH_KEY_SET)   
	{
		Keyvalue_Buffer |= KEY_DN_SET;
	}	
	
	/*------对按下触摸键统一处理.键值------*/
	if (Keyvalue_Buffer == KEY_DN_NULL)
	{
		KeyValue_tmp = KEYVALUE_NOTHING;
	}
	else if (Keyvalue_Buffer == KEY_DN_CFRO)
	{
		KeyValue_tmp = KEYVALUE_ROCF;
	}
	else if (Keyvalue_Buffer == KEY_DN_WIFISET)
	{
		KeyValue_tmp = KEYVALUE_WIFISET;
	}
	else if (Keyvalue_Buffer == KEY_DN_RO)
	{
		KeyValue_tmp = KEYVALUE_RO;		//key.RO
	}
	else if (Keyvalue_Buffer == KEY_DN_SET)
	{
		KeyValue_tmp = KEYVALUE_SET;		//key.set
	}
	else if (Keyvalue_Buffer == KEY_DN_WIFI)
	{
		KeyValue_tmp = KEYVALUE_WIFI;		//key.wifi
	}
	else if (Keyvalue_Buffer == KEY_DN_CF)
	{
		KeyValue_tmp = KEYVALUE_CF;		//key.CF
	}	
	return KeyValue_tmp;		//键值.传送
}

/*----------End of program code----------*/
