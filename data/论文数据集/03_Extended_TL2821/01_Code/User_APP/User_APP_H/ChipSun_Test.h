/******************************************************************************************************************
Copyright: chipsun 2020
File name: LED_Initial.h
Author: 
Version: V00
Description:LED灯IO口的初始化

Others:
Log:2020 11 13 初版
******************************************************************************************************************/
#ifndef _ChipSun_Test_H
#define _ChipSun_Test_H
//*****************************************************************************************************************
extern xdata unsigned char CheckStep;

extern bit F_ChipSunTest;
extern bit F_ChipSunTest1;

//*****************************************************************************************************************
void ChipSun_Test(void);
void ChipSun_Test1(void);
void SetDispdata1(void);
void ChipSun_Test_MainLOOP(void);
	
#endif


