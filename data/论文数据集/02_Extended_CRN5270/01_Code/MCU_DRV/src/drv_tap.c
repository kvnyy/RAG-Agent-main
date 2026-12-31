/*************************************************
Copyright: chipsun 2020
File name: drv_tap.c
Author: 
Version: V00
Description:龙头信号口初始化

Others:
Log:20200611 初版
*************************************************/
/*include----------------------------------------*/
#include "..\MCU_DRV\inc\drv_tap.h"

/*define----------------------------------------------------*/
/*龙头信号线*/ 
#define TAP_PH_PIN  (P_LED_TAP_B_BIT | P_LED_TAP_Y_BIT | P_LED_TAP_R_BIT)
/*function---------------------------------------*/

/*Private function------------------------------*/
/**
*@ Description:龙头灯初始化
* @param req - none
* @param ind - none
* @return none
*/
void tap_io_init(void)
{	
	DATAH &= ~TAP_PH_PIN;	//PH.预赋值.0xff 
	TRISH &= ~TAP_PH_PIN;	//GPIO->out (0-out,1-in)		
}










