/*************************************************
Copyright: chipsun 2020
File name: HighLowPresure.c
Author: 
Version: V00
Description:RO机高低压开关的判断

Others:
Log:20200611 初版
*************************************************/
/*include------------------------------------------*/
#include "..\MCU_DRV\inc\drv_highlowsw.h"

/*define------------------------------------------*/
/*高低压开关引脚*/
#define HLSW_PB_PININ (P_HW_PRESS_BIT) //输入引脚
//#define HLSW_PA_PININ (P_HW_PRESS_BIT) //输入引脚
/*private variable--------------------------------*/

/*Private function--------------------------------*/
/**
*@ Description:高低压开关输入口初始化
* @param req - none
* @param ind - none
* @return none
*/
void H_L_PresureSW_IO_init(void)
{
	/*PB4*/
	DATAB &= ~HLSW_PB_PININ;	//PB.预赋值.0xff
	TRISB |= HLSW_PB_PININ;	//GPIO->out (0-out,1-in)
//	BUS2_REG_CLR(PU_PC,HLSW_PC_PININ); //PC.PU上拉 
	
//	/*PA2*/
//	DATAA &= ~HLSW_PA_PININ;	//PA.预赋值.0xff
//	TRISA |= HLSW_PA_PININ;	//GPIO->out (0-out,1-in)	
}

