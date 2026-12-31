/**************************************************************************
Copyright	: 
File name	: api_key.c
Author	 	: 
Version	 	: V0.0
Created Date	：2023/11/17
Function 	: 读取按键键值
Description	: none
***************************************************************************/
/*-------------------------------------------------------------------------/
Version Record:
Update List:	V0.0
1.初始模板版本创建.
2.获取触摸库的按键码,处理好有效键值,返回给上层.
**------------------------------------------------------------------------*/

/*include---------------------------------------------------*/
#include "api_key.h"

/*----------------------------------------------------------*/

/*define----------------------------------------------------*/

/*define.typedef-------------------------------*/
/*------触摸通道对应按键值列表------*/
#define NK 	0x000000			  //no key
//** keys_flag **/
//#define TK00	0x000001			//SNS00
//#define TK01	0x000002			//SNS01
//#define TK02	0x000004			//SNS02
//#define TK03	0x000008			//SNS03
//#define TK04	0x000010			//SNS04
//#define TK05	0x000020			//SNS05
//#define TK06	0x000040			//SNS06
//#define TK07	0x000080			//SNS07
//#define TK08	0x000100			//SNS08
//#define TK09	0x000200			//SNS09
//#define TK10	0x000400			//SNS10
//#define TK11	0x000800			//SNS11
//#define TK12	0x001000			//SNS12
//#define TK13	0x002000			//SNS13
//#define TK14	0x004000			//SNS14
//#define TK15	0x008000			//SNS15
//#define TK16	0x010000			//SNS16
//#define TK17	0x020000			//SNS17
//#define TK18	0x040000			//SNS18
//#define TK19	0x080000			//SNS19
//#define TK20	0x100000			//SNS20
//#define TK21	0x200000			//SNS21
//#define TK22	0x400000			//SNS22
//#define TK23	0x800000			//SNS23
//#define TK24	0x1000000			//SNS24
//#define TK25	0x2000000			//SNS25
//#define TK26	0x4000000			//SNS26
//#define TK27	0x8000000			//SNS27
#define TK28	0x10000000			//SNS28
#define TK29	0x20000000			//SNS29
#define TK30	0x40000000			//SNS30
#define TK31	0x80000000			//SNS31
#define TK32	0x100000000			//SNS32
#define TK33	0x200000000			//SNS33
#define TK34	0x400000000			//SNS34
#define TK35	0x800000000			//SNS35

//#define TOUCH_KEY_CB		TK45		//tkey.CB
#define TOUCH_KEY_RST		TK35		//tkey.
#define TOUCH_KEY_OPT		TK31		//tkey.

#define KEY_DN_NULL		0X00		//key_dn.null
#define KEY_DN_RST		0x02		//key_dn.RST
#define KEY_DN_OPT		0x04		//key_dn.OPT
#define KEY_DN_MUX    (KEY_DN_RST + KEY_DN_OPT) //复合按键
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
	KEY_VALUE_T KeyValue_tmp;
	uint8_t Keyvalue_Buffer;
	
	Keyvalue_Buffer = 0;
	/*------读取触摸按键.低区------*/
	if (keys_flag & TOUCH_KEY_RST)
	{
		Keyvalue_Buffer |= KEY_DN_RST;
	}	

	if (keys_flag & TOUCH_KEY_OPT) 
	{
		Keyvalue_Buffer |= KEY_DN_OPT; 
	}
	
	/*------对按下触摸键统一处理.键值------*/
	if (Keyvalue_Buffer == KEY_DN_NULL)
	{
		KeyValue_tmp = KEYVALUE_NOTHING;
	}
	else if (Keyvalue_Buffer == KEY_DN_MUX)
	{
		KeyValue_tmp = KEYVALUE_MUX;
	}
	else if (Keyvalue_Buffer == KEY_DN_RST)
	{
		KeyValue_tmp = KEYVALUE_RST;		//key.RST
	}
	else if (Keyvalue_Buffer == KEY_DN_OPT)
	{
		KeyValue_tmp = KEYVALUE_OPT;		//key.OPT
	}	
	return KeyValue_tmp;		//键值.传送
}

/*----------End of program code----------*/
