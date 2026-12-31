/******************************************************************************************************************
Copyright: chipsun 2020
File name: LED_Initial.C
Author: 陈家升
Version: V00
Description:LED灯IO口的初始化

Others:
Log:2020 11 13 初版
******************************************************************************************************************/
#include ".\CTK_Library\Config.h"
//*****************************************************************************************************************	
#include "User_HAL/User_HAL_H/00_User_HAL.h"
#include "User_APP/User_APP_H/00_User_APP.h"
//*****************************************************************************************************************
#define POWER_DETE_MAINLOOP_TIME_MS   (5)           //周期ms 
#define POWER_DETE_ms         				(10/POWER_DETE_MAINLOOP_TIME_MS)    	//20ms
#define POWER_DETE_1S         				(1000/POWER_DETE_MAINLOOP_TIME_MS)    //1s
#define POWER_DETE_5s         				(5000/POWER_DETE_MAINLOOP_TIME_MS) 	 	//5S
#define POWER_DETE_MAX         				(POWER_DETE_5s+1)  										//最大值

//*****************************************************************************************************************
#define POWER_Drop_ADC								23
#define POWER_OFF_V										3000

//*****************************************************************************************************************
xdata TimeDly_t POWER_DETE_TimeDly;                    //

static xdata uint16_t SW_DETE_Count1;
static xdata uint16_t SW_DETE_Count2;

xdata uint16_t POWER_Drop_V;

bit F_POWER_Drop = 0;                                        //掉电旗标

//*****************************************************************************************************************
//LED的IO口初始化
//*****************************************************************************************************************
//void POWER_Drop_MAINLOOP(void)
//{
//	if(TimeDly_ms(&POWER_DETE_TimeDly,POWER_DETE_MAINLOOP_TIME_MS) == 1)
//	{
////		POWER_Drop_V = Get_ADC(POWER_Drop_ADC);
//		
////		if(POWER_Drop_V > POWER_OFF_V)
//		if(IO_POWER_Drop)
//		{//持续200m秒低电平，将掉电旗标置1；并将所有负载都关闭
//			SW_DETE_Count2 = 0;
//			SW_DETE_Count1++;			
//			
////***************************************************************************************************************** 			
//			if(SW_DETE_Count1>POWER_DETE_MAX)
//			{//防溢出
//				SW_DETE_Count1 = POWER_DETE_MAX;
//				
//			}
//			
//			if(SW_DETE_Count1 == POWER_DETE_1S)
//			{//持续1秒高电平将掉电旗标清除
//				F_POWER_Drop = 0;
//				
//			}					
//			
//		}
//		else
//		{
//			SW_DETE_Count1 = 0;
//			SW_DETE_Count2++;	
//			if(SW_DETE_Count2>POWER_DETE_MAX)
//			{//防溢出
//				SW_DETE_Count2 = POWER_DETE_MAX;
//				
//			}
////			if(SW_DETE_Count2 == POWER_DETE_ms)
////			{//持续200m秒低电平，将掉电旗标置1；并将所有负载都关闭
//				F_POWER_Drop = 1;
//				
////			}					
//			
//		}
//	}
//	
////***************************************************************************************************************** 			
//	if(F_POWER_Drop)
//	{
//		F_POWERON = 0;
//	}
//	else
//	{
//		if((F_DustERR)||(F_MotoerERR))
//		{
//			F_POWERON = 0;
//		}
//		else
//		{
//			F_POWERON = 1;		
//		}
//	}
//	
//}

//xdata uint8_t String_Code[9] = {'1','2','3','4','5','6','7','8','9'};
//xdata uint16_t CRC_CheckSum;
////*****************************************************************************************************************
//// CRC CCITT (0x1021)   多项式：x16+x12+x5+1  初始值: 0xFFFF
////*****************************************************************************************************************
//uint16_t CRC_16_1021(uint8_t *message ,uint8_t len)
//{
//	uint8_t i,j;
//	uint16_t CRC_Reg=0xFFFF;
//	
//	for(i=0;i<len;i++)
//	{
//		CRC_Reg = CRC_Reg ^ (message[i]<<8);

//		for(j=0;j<8;j++)
//		{
//			if(CRC_Reg & 0x8000)		
//			{//高位为1
//				CRC_Reg =(CRC_Reg<<=1)^0x1021;
//				
//			}
//			else
//			{
//				CRC_Reg<<=1;
//				
//			}
//			
//		}
//		
//	}
//	return CRC_Reg;
//	
//}

//void Get_CRC16()
//{
//	
//	CRC_CheckSum = CRC_16_1021(&String_Code,9);
//	
//}

