/*************************************************
Copyright: chipsun 2020
File name: api_flow_deal.h
Author: 
Version: V00
Description:流量计信号判断

Others:
Log:20200611 初版
*************************************************/
#ifndef API_FLOW_DEAL_H
#define API_FLOW_DEAL_H
/*include--------------------------------------------------*/
#include "..\MCU_DRV\inc\drv_flow_gpio.h"

/*define---------------------------------------------------*/

/*globle variable------------------------------------------*/

/*globle bit------------------------------------------*/
extern bit g_f_flowOn; //流量标志
extern bit g_f_flowSW; //流量计开关信号
/*exported function----------------------------------------*/

/**
*@ Description:流量计的检测，在185us中断实际里面调用
* @param req - none
* @param ind - none
* @return none
*/
void Flow_Chk_isr(void);

#endif

