//*****************************************************************************************************************	
//Copyright: chipsun 2020
//File name: LED_Disp.c
//Author: 
//Version: V00
//Description:LED灯扫描驱动
//Others:
//Log:20200611 初版
//*****************************************************************************************************************	
#include "User_HAL/User_HAL_H/00_User_HAL.h"
#include "User_APP/User_APP_H/00_User_APP.h"
//*****************************************************************************************************************	
// LED复用 
#define VALUE_SEGA				0x01						//LED_SEGA点亮的对应值
#define VALUE_SEGB				0x02						//LED_SEGB点亮的对应值
#define VALUE_SEGC				0x04						//LED_SEGC点亮的对应值
#define VALUE_SEGD				0x08						//LED_SEGD点亮的对应值
#define VALUE_SEGE				0x10						//LED_SEGE点亮的对应值
#define VALUE_SEGF				0x20						//LED_SEGF点亮的对应值
#define VALUE_SEGG				0x40						//LED_SEGG点亮的对应值
#define VALUE_SEGDp				0x80						//LED_SEGDp点亮的对应值

//*****************************************************************************************************************	
xdata unsigned char LEDBUFF[16] ={0};
xdata unsigned char ScanOrder;
xdata unsigned char LEDOUT;

//*****************************************************************************************************************	
bit F_FirstPOWER;									//上电后1秒内旗标



//*****************************************************************************************************************	 
// 1MS
//*****************************************************************************************************************	
void LED_Disp()
{

//*****************************************************************************************************************		
	LED_SEG1 = LED_OFF;
	LED_SEG2 = LED_OFF;
	LED_SEG3 = LED_OFF;
	LED_SEG4 = LED_OFF;
	LED_SEG5 = LED_OFF;		
	
	LED_COM0 = COM_OFF;
	LED_COM1 = COM_OFF;
	LED_COM2 = COM_OFF;
	LED_COM3 = COM_OFF;
	ScanOrder++;
//*****************************************************************************************************************	
//睡眠模式下 单扫描睡眠LED	
	if(((F_POWERON)&&(F_Sleep))||((!F_ChipSunTest)&&(!F_POWERON)&&(!F_FirstPOWER)))
	{
		if(ScanOrder>= 12)
		{
			ScanOrder = 0;
		}
		
		if(!F_POWERON)
		{
			if(ScanOrder == 0)
			{
				LED_SEG1 = LED_ON;
				LED_COM3 = COM_ON;
			}
		}		
		else 
		{
			if(ScanOrder == 0)
			{//睡眠
				LED_SEG2 = LED_ON;
				LED_COM3 = COM_ON;

			}
			
		}
		return;
	}	
//*****************************************************************************************************************		
	if(ScanOrder > 3)
	{
		 ScanOrder = 0;
	}
// 数据	
	LEDOUT = LEDBUFF[ScanOrder];
	
//*****************************************************************************************************************	
  if(LEDOUT & VALUE_SEGA)
	{
			LED_SEG1 =LED_ON;
	}
	else
	{
			LED_SEG1 =LED_OFF;
	}
	
	if(LEDOUT & VALUE_SEGB)
	{
			LED_SEG2 =LED_ON;
	}
	else
	{
			LED_SEG2 =LED_OFF;
	}
	
	if(LEDOUT & VALUE_SEGC)
	{
			LED_SEG3 =LED_ON;
	}
	else
	{
			LED_SEG3 =LED_OFF;
	}
	
	if(LEDOUT & VALUE_SEGD)
	{
			LED_SEG4 =LED_ON;
	}
	else
	{
			LED_SEG4 =LED_OFF;
	}
	
	if(LEDOUT & VALUE_SEGE)
	{
			LED_SEG5 =LED_ON;
	}
	else
	{
			LED_SEG5 =LED_OFF;
	}
	
//*****************************************************************************************************************	
	if(ScanOrder ==0)
	{
		LED_COM0 =COM_ON;				
	}
	else if(ScanOrder ==1)
	{			
		LED_COM1 =COM_ON;
	}
	else if(ScanOrder ==2)
	{
		LED_COM2 =COM_ON;
	}
	else if(ScanOrder ==3)
	{		
		LED_COM3 =COM_ON;
	}	

}




