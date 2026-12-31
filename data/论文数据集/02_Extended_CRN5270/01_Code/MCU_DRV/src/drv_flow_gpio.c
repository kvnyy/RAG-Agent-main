/*************************************************
Copyright: chipsun 2020
File name: drv_flow_gpio.c
Author: 
Version: V00
Description:流量计口的初始化

Others:
Log:20200611 初版
*************************************************/
/*include------------------------------------------*/
#include "..\MCU_DRV\inc\drv_flow_gpio.h"

/*define------------------------------------------*/
/*高低压开关引脚*/
#define FLOW_PB_PININ (P_FLOW_BIT|P_INFLOW_BIT) //输入引脚

/*private variable--------------------------------*/

/*Private function--------------------------------*/
/**
*@ Description:流量计口初始化
* @param req - none
* @param ind - none
* @return none
*/
void FLOW_IO_init(void)
{
	/*PB2-3*/
	DATAB &= ~FLOW_PB_PININ;	//PB.预赋值.0xff
	TRISB |= FLOW_PB_PININ;	//GPIO->out (0-out,1-in)	
	BUS2_REG_SET(PU_PB,FLOW_PB_PININ); //PB.PU上拉 
}

