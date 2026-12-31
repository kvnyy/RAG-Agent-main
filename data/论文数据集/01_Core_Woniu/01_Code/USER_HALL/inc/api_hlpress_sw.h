/*************************************************
Copyright: chipsun 2020
File name: api_hlpress_sw.h
Author: 
Version: V00
Description:高低压开关判断

Others:
Log:20200611 初版
*************************************************/
#ifndef API_HLPRESS_SW_H
#define API_HLPRESS_SW_H

#ifdef __cplusplus
extern "C" {
#endif

/*include--------------------------------------------------*/
#include "drv_gpio.h"

/*define---------------------------------------------------*/
//#define HIGHTLOWSW_TIMEBASE_MS  (5)      //4MS时机

#define WorkStateB0_SWL 0x01     //低压开关
#define WorkStateB0_SWH 0x02     //高压开关
//#define WorkStateB0_FLOW 0x04    //流量信号
#define WorkStateB0_TapHall 0x08 //龙头霍尔信号

#define WorkStateB0_SWHTAPHALL (WorkStateB0_SWH + WorkStateB0_TapHall)
/*globle variable------------------------------------------*/
/*高低压开关状态*/
extern uint8_t g_State_SW; //驱动开关状态

/*exported function----------------------------------------*/

/**
*@ Description:高压开关状态判断,在10ms的函数里面循环
* @param req - none
* @param ind - none
* @return none
*/
void SwScan_mainloop(void);

/*----------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

#endif

