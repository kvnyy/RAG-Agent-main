/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2021
File name	: drv_eep.h
Author	 	: 黄小岩
Version	 	: V0.0
Created Date	：2021/02/25
Function 	: EEPROM存储的配置
Description	: none
***************************************************************************/

/*Define to prevent recursive inclusion---------------------*/
#ifndef _DRV_EEP_H_
#define _DRV_EEP_H_

/*include---------------------------------------------------*/
#include <dataconfig.h>
#include <datatype.h>
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/
//0x5b地址的REG_DATA[0]:EEP_SELECT写1为选择NVR3和NVR4作为EEP功能,写0为选择mainblock最后1K作为EEP功能
#define EEP_SEL(reg_data)			BUS2_REG_WRITE(0x5b,reg_data)			//eep_select:0-main block最后1K,1-NVR
#define EEPROM_ERASE_TIMER_SET(x)  		{SPROG_TIM &= (~0x1F);SPROG_TIM |= (0x1F&x);}	//擦出时间选择(0~9):1ms~10ms(步进1ms)+0.13ms,>9:9.13ms
#define EEPROM_WRITE_TIMER_SET()  		{SPROG_TIM &= (~0xE0);SPROG_TIM |= (0xE0);}	//字节写时间选择(23.5)us

// 0x7FC0-0x7FFF	(系统保留区，不允许使用)
// 0x7F80 倒数第2页，起始地址.
//#define		L_ISP_ADDR1	0x7F40	//倒数第3页
//#define		L_ISP_ADDR2	0x7F00	//倒数第4页

/*Function declare------------------------------------------*/
extern void Eeprom_Init(void);			//Eeprom擦写时间初始化
extern void Eeprom_Erase_Page(void);		//Eeprom页擦除
extern bit Eeprom_Write_Byte_Check(uint8_t page,uint16_t addr,uint8_t write_byte);	//Eeprom写入1byte数据并做校验
extern void Eeprom_Write_Byte(uint16_t sAddr,uint8_t sData);			//Eeprom写1byte数据
extern uint8_t Eeprom_Read_Byte(uint8_t page,uint16_t Byte_N);			//Eeprom读数据

/*----------------------------------------------------------*/

#endif
