/*************************************************
Copyright: 
File name: api_mix_io.h
Author: 
Version: V00
Description:高低压开关判断

Others:
Log:20200611 初版
*************************************************/
#ifndef API_MIX_IO_H
#define API_MIX_IO_H

#ifdef __cplusplus
extern "C" {
#endif

/*include--------------------------------------------------*/
#include "drv_gpio.h"

/*define---------------------------------------------------*/
//#define HIGHTLOWSW_TIMEBASE_MS  (5)      //4MS时机

#define DIP1_SW_STA  0x01          //拨码开关0
#define DIP2_SW_STA  0x02          //拨码开关1

#define PROC_400G_OPT (DIP1_SW_STA + DIP2_SW_STA) //400G机型
// #define PROC_600G_OPT  DIP2_SW_STA                //600G机型
#define PROC_800G_OPT  DIP2_SW_STA                 //800G机型
#define PROC_1000G_OPT DIP1_SW_STA                 //1000G机型
/*globle variable------------------------------------------*/
/*高低压开关状态*/
extern uint8_t g_Dip_SW_sta; //拨码开关状态

/*exported function----------------------------------------*/

/**
*@ Description:拨码开关处理
* @param req - none
* @param ind - none
* @return none
*/
void DIPSwScan_mainloop(void);

/*----------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

#endif

