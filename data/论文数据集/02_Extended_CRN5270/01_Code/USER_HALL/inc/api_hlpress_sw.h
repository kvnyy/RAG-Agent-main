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
/*include--------------------------------------------------*/
#include "..\MCU_DRV\inc\drv_highlowsw.h"

/*define---------------------------------------------------*/
#define HIGHTLOWSW_TIMEBASE_MS  (5)      //4MS时机

#define WorkStateB0_SWL 0x01     //低压开关
#define WorkStateB0_SWH 0x02     //高压开关
#define WorkStateB0_FLOW 0x04    //流量信号
#define WorkStateB0_TapHall 0x08 //龙头霍尔信号
#define WorkStateB0_ClenWat_SW 0x10 //使能纯水开关
/*globle variable------------------------------------------*/
/*高低压开关状态*/
extern xdata uint8_t g_State_SW; //驱动开关状态

/*临时变量纯水开关*/
extern bit g_TapPur_sw;        //龙头控制开纯水
extern bit g_TapClean_sw;      //龙头控制开净水
/*exported function----------------------------------------*/

/**
*@ Description:高压开关状态判断,在4ms的函数里面循环
* @param req - none
* @param ind - none
* @return none
*/
void SwScan_mainloop(void);

#endif

