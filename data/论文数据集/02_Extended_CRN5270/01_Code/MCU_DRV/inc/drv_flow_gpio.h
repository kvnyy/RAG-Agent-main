/*************************************************
Copyright: chipsun 2020
File name: drv_flow_gpio.h
Author: 
Version: V00
Description:流量计口的初始化

Others:
Log:20200611 初版
*************************************************/
#ifndef FLOW_GPIO_H
#define FLOW_GPIO_H

/*include---------------------------------------*/
#include <dataconfig.h>
#include <datatype.h>
/*define----------------------------------------*/
/*高低压开关*/
#define P_INFLOW_CHK	PB3					//进水流量计
#define P_INFLOW_BIT	BIT3				//

#define P_FLOW_CHK	PB2						//出水流量计
#define P_FLOW_BIT	BIT2					//


/*globle variable-------------------------------*/

/*function--------------------------------------*/
void FLOW_IO_init(void);     

#endif





