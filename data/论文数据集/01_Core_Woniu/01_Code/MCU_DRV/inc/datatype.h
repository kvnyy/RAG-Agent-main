/**************************************************************************
Copyright	: 
File name	: datatype.h
Author	 	: 
Version	 	: V0.2
Created Date	：2020/12/18
Description	: 常用数据类型的定义for C51
***************************************************************************/
/*-------------------------------------------------------------------------/
Version Record:
**------------------------------------------------------------------------*/

/*Define to prevent recursive inclusion---------------------*/
#ifndef _DATA_TYPE_H_
#define _DATA_TYPE_H_

/*include---------------------------------------------------*/
#include "stdint.h"
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/
//uchar,uint,ulong
//#ifndef uchar
//#define uchar	unsigned char
//#endif

//#ifndef uint
//#define uint	unsigned int
//#endif

//#ifndef ulong
//#define ulong	unsigned long
//#endif

//u8,u16,u32
//#ifndef u8
//#define u8	unsigned char
//#endif

//#ifndef u16
//#define u16	unsigned int
//#endif

//#ifndef u32
//#define u32	unsigned long
//#endif

////uint8_t,uint16_t,uint32_t
//#ifndef uint8_t
//#define uint8_t unsigned char
//#endif  // uint8_t

//#ifndef uint16_t
//#define uint16_t unsigned int
//#endif  // uint16_t

//#ifndef uint32_t
//#define uint32_t unsigned long
//#endif  // uint32_t

//
//#ifdef GLOBAL
//	#define EXT
//#else
//	#define EXT extern
//#endif
//-------------------------------------------------------
//typedef union
//-------------------------------------------------------
/*---------------------------**
**   8位变量位映射(位域)     **
**---------------------------**/
typedef union
{
        uint8_t byte;
        struct
        {
		uint8_t b0:1;
		uint8_t b1:1;
		uint8_t b2:1;
		uint8_t b3:1;
		uint8_t b4:1;
		uint8_t b5:1;
		uint8_t b6:1;
		uint8_t b7:1;
	} bits;
} CS_8Bit_Type;

/*---------------------------**
**   1字节的高/低半字节映射  **
**---------------------------**/
typedef union
{
        uint8_t byte;
        struct
        {
		uint8_t low:4;
		uint8_t high:4;
	} nibbles;
} CS_OneByte_Type;

/*---------------------------**
**    2字节的高/低字节映射   **
**---------------------------**/
typedef union
{
        uint16_t uniWord;
        uint8_t uniByte[2];
        struct
        {
		uint8_t high;
		uint8_t low;
	} bytes;
} CS_TwoByte_Type;

/*---------------------------**
**     4字节的相应字节映射   **
**---------------------------**/
typedef union
{
	uint32_t uniDWord;
	uint16_t uniWord[2];
	uint8_t uniByte[4];
} CS_FourByte_Type;

//-------------------------------------------------------

#endif
