/******************************************************************************************************************
Copyright: chipsun 2020
File name: LED_Initial.C
Author: 陈家升
Version: V00
Description:LED灯IO口的初始化
 
Others:
Log:2020 11 13 初版
******************************************************************************************************************/
#include "User_HAL/User_HAL_H/00_User_HAL.h"


//*****************************************************************************************************************
//LED的IO口初始化
//*****************************************************************************************************************
void LED_Initial(void)
{
	LED_SEG1_Initial();	
	LED_SEG2_Initial();	
	LED_SEG3_Initial();	
	LED_SEG4_Initial();	
	LED_SEG5_Initial();	
	
	LED_COM0_Initial();
	LED_COM1_Initial();
	LED_COM2_Initial();
	LED_COM3_Initial();

	LED_COM0 = COM_OFF;
	LED_COM1 = COM_OFF;	
	LED_COM2 = COM_OFF;
	LED_COM3 = COM_OFF;	
}




