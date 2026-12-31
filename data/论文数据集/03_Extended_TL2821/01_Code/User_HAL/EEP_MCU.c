//*****************************************************************************************************************
//  * @file    eep_mcu.c
//  * @attention
//  * (c)Copyright  chipsum CO.,Ltd 2020
//  * ALL RIGHTS RESERVED
//  * Discribe: 
//  *
//  * Author  : 
//  * Compiler: Keil 5
//  * Update List:
//  *
//*****************************************************************************************************************
#include "User_HAL/User_HAL_H/00_User_HAL.h"

#include "intrins.h"
//*****************************************************************************************************************
//擦出时间选择(0~9)：EEP_SELECT = 0时，1ms~10ms(步进1ms)+0.13ms,EEP_SELECT = 1时，0~9:0.5ms~5ms(0.5)+0.065ms
#define EEPROM_ERASE_TIMER_SET(x)  		{SPROG_TIM &= (~0x1F);SPROG_TIM |= (0x1F&x);}
//默认固定为2，字节写时间固定23.5us
#define EEPROM_WRITE_TIMER_SET(x)  		{SPROG_TIM &= (~0xE0);SPROG_TIM |= (0xE0&(x<<5));}

//0x20地址的REG_DATA[0]:EEP_SELECT写1为选择NVR3和NVR4作为EEP功能,写0为选择mainblock最后1K作为EEP功能
#define EEP_SEL(reg_addr,reg_data) Write_REG(reg_addr,reg_data)
//*****************************************************************************************************************
//函数名称： void Eeprom_Init(void)
//函数功能： Eeprom_Init擦写时间初始化
//输入参数： 无
//输出参数： 无
//返 回 值： 无
//*****************************************************************************************************************
void Eeprom_Init(void)
{
//擦出时间选择(0~9)：EEP_SELECT = 0时，1ms~10ms(步进1ms)+0.13ms,EEP_SELECT = 1时，0~9:0.5ms~5ms(0.5)+0.065ms	
	EEPROM_ERASE_TIMER_SET(9);
	EEPROM_WRITE_TIMER_SET(2);//默认固定为2，字节写时间固定23.5us
}

//*****************************************************************************************************************
//函数名称： void Eeprom_Erase_Page(void)
//函数功能： Eeprom页擦除
//输入参数： 无
//输出参数： 无
//返 回 值： 无
//*****************************************************************************************************************
void Eeprom_Erase_Page(void)
{
	EA = 0;//关总中断；
	
	REG_ADDR = 0x20;
	REG_DATA =  0;
//擦出时间选择(0~9)：EEP_SELECT = 0时，1ms~10ms(步进1ms)+0.13ms,EEP_SELECT = 1时，0~9:0.5ms~5ms(0.5)+0.065ms	
	EEPROM_ERASE_TIMER_SET(4);
	SPROG_ADDR_L = 0x00;
	SPROG_ADDR_H = 0x00;
	SPROG_ADDR_H &= ~(0x04);//选择要写的页
	
	SPROG_CMD = 0x96;
	
	_nop_();
	_nop_();
	_nop_();
	_nop_();
	SPROG_ADDR_L = 0x00;
	SPROG_ADDR_H = 0x00;
	REG_ADDR = 0x00;REG_DATA =  0;
	EA = 1;//开总中断
}

//*****************************************************************************************************************
//函数名称： bit Eeprom_Write_Byte(uchar page,uint addr,uchar write_byte)
//函数功能： Eeprom写数据
//输入参数： uchar rank：选择将要写入的页；uint addr:当前页对应的地址(0~1023)；uchar write_byte：将要写入的数据;
//           uchar write_time:写操作时间选择：建议固定为7；(0-7)-(26,28,30,32,34,36,38,40)us
//输出参数： 无
//返 回 值： 0:写成功；1：写失败；
//*****************************************************************************************************************		
bit Eeprom_Write_Byte(uint8_t page,uint16_t addr,uint8_t write_byte)
{	
	uint16_t i = 0;
	bit Write_OK = 0;
	EA = 0;//关总中断；
	REG_ADDR = 0x20;REG_DATA =  0;
	SPROG_ADDR_L = 0x00;
	SPROG_ADDR_H = 0x00;
	SPROG_ADDR_H &= ~(0x04);//选择要写的页
	SPROG_ADDR_L = addr;
	SPROG_ADDR_H |= (addr>>8)&0x03;//选择要入地址
	SPROG_DATA = write_byte;//准备写入的数据
	
	SPROG_CMD = 0x69;

	_nop_();
	_nop_();
	_nop_();
	_nop_();
	SPROG_ADDR_L = 0x00;
	SPROG_ADDR_H = 0x00;
	if(Eeprom_Read_Byte(page,addr)== write_byte)
	{
			Write_OK = 0;
	}
	else
	{
			Write_OK = 1;
	}
	REG_ADDR = 0x00;
	REG_DATA =  0;
	EA = 1;//开总中断
	return Write_OK;
		
}

//*****************************************************************************************************************
//函数名称： uchar Eeprom_Read_Byte(uchar page,uint Byte_N)
//函数功能： Eeprom读数据
//输入参数： uchar page：选择将要读取的页；uint Byte_N：读取页的第Byte_N字节;
//输出参数： 无
//返 回 值： 返回读页的第Byte_N字节的内容；
//*****************************************************************************************************************
uint8_t Eeprom_Read_Byte(uint8_t page,uint16_t Byte_N)
{	
	uint8_t code *P_Rank;
	P_Rank = 0x3C00 - page*1024; 
	return (*(P_Rank + Byte_N));	
}	

	
	