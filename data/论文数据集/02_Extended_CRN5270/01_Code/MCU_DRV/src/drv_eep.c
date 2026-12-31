/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2021
File name	: drv_eep.c
Author	 	: 黄小岩
Version	 	: V0.0
Created Date	：2021/02/25
Function 	: EEPROM存储的配置
Description	: none
***************************************************************************/
/*-------------------------------------------------------------------------/
Version Record:
Update List:	V0.0 2021/02/25 (黄小岩)
1.初始模板版本创建.
**------------------------------------------------------------------------*/

/*include---------------------------------------------------*/
#include "..\MCU_DRV\inc\drv_eep.h"
#include <intrins.h>		// for _nop_
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/


/*Private Variable------------------------------------------*/
uint16_t Rom_Code_Offset = 0;	//CODE 区域的地址偏移量

/*Function declare------------------------------------------*/
void Eeprom_Init(void);			//Eeprom擦写时间初始化
void Eeprom_Erase_Page(void);		//Eeprom页擦除
bit Eeprom_Write_Byte_Check(uint8_t page,uint16_t addr,uint8_t write_byte);	//Eeprom写入1byte数据并做校验
void Eeprom_Write_Byte(uint16_t sAddr,uint8_t sData);			//Eeprom写1byte数据
uint8_t Eeprom_Read_Byte(uint8_t page,uint16_t Byte_N);			//Eeprom读数据
uint16_t Read_ROM_Offset(void);		//读取CODE偏移地址

/*Function--------------------------------------------------*/
/*----------Start of program code----------*/

//==============================================================================//
/*
*@Function	: Eeprom_Init
*@Description	: Eeprom擦写时间初始化
*@param in	: none
*@param		: none
*@return	: none
*/
//==============================================================================//
void Eeprom_Init(void)
{
	EEP_SEL(0);			//EEP选择:0-main block最后1K,1-NVR
	EEPROM_ERASE_TIMER_SET(4);	//EEP_SELECT=0时，擦除时间选择(0~9):1ms~10ms(步进1ms)+0.13ms,>9:9.13ms，EEP_SELECT=1时，擦除时间选择(0~9):0.5ms~5ms(步进1ms)+0.0652ms,>9:4.5652ms，推荐5ms
	EEPROM_WRITE_TIMER_SET();	//字节写时间选择(23.5)us
	Rom_Code_Offset = Read_ROM_Offset();	//读取rom Code偏移地址
}
//==============================================================================//
/*
*@Function	: Read_ROM_Offset
*@Description	: 读取CODE偏移地址
*@param in	: none
*@param		: none
*@return	: [rom_offset]:返回CODE偏移地址
		  CFG_BOOT_SEL = 0时,返回0x800;
		  CFG_BOOT_SEL = 1时,返回0x1000;
		  CFG_BOOT_SEL = 2时,返回0x2000;
		  CFG_BOOT_SEL = 3时,返回0x0000;
*/
//==============================================================================//
uint16_t Read_ROM_Offset(void)
{
	uint16_t rom_offset = 0;
	
	EA = 0;
	REG_ADDR = 0x6C;
	rom_offset = (((uint16_t)REG_DATA) << 8);
	REG_ADDR = 0x6B;
	rom_offset |= REG_DATA;
	EA = 1;
	
	return rom_offset;
}
//==============================================================================//
/*
*@Function	: Eeprom_Erase_Page
*@Description	: Eeprom页擦除
*@param in	: none
*@param		: none
*@return	: none
*/
//==============================================================================//
void Eeprom_Erase_Page(void)
{
	EA = 0;				//关总中断

	EEP_SEL(0);			//选择EEP
	SPROG_ADDR_L = 0x00;		//eeprom.起始地址L
	SPROG_ADDR_H = 0x00;		//eeprom.起始地址H
	SPROG_ADDR_H &= ~(0x7C);	//选择要写的页
	
	SPROG_CMD = 0x96;		//EEPROM.页擦命令
	
	_nop_();			//delay
	_nop_();
	_nop_();
	_nop_();
	
	SPROG_ADDR_L = 0x00;
	SPROG_ADDR_H = 0x00;

	EA = 1;				//开总中断
}
//==============================================================================//
/*
*@Function	: Eeprom_Write_Byte_Check
*@Description	: Eeprom写入1byte数据并做校验
*@Detailed	: (uchar write_time:写操作时间选择：建议固定为23.5us)
*@param in	: page,addr,write_byte
*@param		: [page]:选择将要写入的页;[addr]:当前页对应的地址(0~1023);[write_byte]:待写入的数据
*@return	: [bit Write_Check]:TRUE-1.写入成功;FALSE-0.写失败
*/
//==============================================================================//
bit Eeprom_Write_Byte_Check(uint8_t page,uint16_t addr,uint8_t write_byte)
{
	bit Write_Check = 0;
	
	Eeprom_Write_Byte(addr,write_byte);		//write 1 byte
	
	if(Eeprom_Read_Byte(page,addr) == write_byte)	//回读数据.对比
	{
		Write_Check = TRUE;	//成功
	}
	else
	{
		Write_Check = FALSE;	//失败
	}
	
	return Write_Check;
}
//==============================================================================//
/*
*@Function	: Eeprom_Write_Byte
*@Description	: Eeprom写1byte数据
*@Detailed	: (uchar write_time:写操作时间选择：建议固定为23.5us)
*@param in	: sAddr,sData
*@param		: [sAddr]:当前页对应的地址(0~1023);[sData]:待写入的数据
*@return	: none
*/
//==============================================================================//
void Eeprom_Write_Byte(uint16_t sAddr,uint8_t sData)
{
	EA = 0;				//关总中断
	
	SPROG_ADDR_L = 0x00;		//eeprom.起始地址L
	SPROG_ADDR_H = 0x00;		//eeprom.起始地址H
	SPROG_ADDR_H &= ~(0x7C);	//选择要写的页
	SPROG_ADDR_L = sAddr;
	SPROG_ADDR_H |= (sAddr>>8)&0x03;//选择要写入地址
	SPROG_DATA = sData;		//准备写入的数据
	
	SPROG_CMD = 0x69;		//EEPROM.字节烧写
	
	_nop_();			//delay
	_nop_();
	_nop_();
	_nop_();
	
	SPROG_ADDR_L = 0x00;
	SPROG_ADDR_H = 0x00;
	
	EA = 1;				//开总中断
}
//==============================================================================//
/*
*@Function	: Eeprom_Read_Byte
*@Description	: Eeprom读数据
*@param in	: page,Byte_N
*@param		: [page]:选择将要读取的页(只有1页,固定值0);[Byte_N]:读取页的第Byte_N字节 (0-1023)
*@return	: 返回读页的第Byte_N字节的数据.
*/
//==============================================================================//
uint8_t Eeprom_Read_Byte(uint8_t page,uint16_t Byte_N)
{
	uint8_t code *P_Rank;
	P_Rank = (0xFC00 - (page*1024) - Rom_Code_Offset);	//eeprom.起始地址
	return (*(P_Rank + Byte_N));		//读取指定地址数据
}

/*----------End of program code----------*/
