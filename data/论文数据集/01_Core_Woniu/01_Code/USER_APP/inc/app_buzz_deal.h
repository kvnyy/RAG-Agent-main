/*************************************************
Copyright: chipsun 2020
File name: app_buzz_deal.h
Author: 
Version: V00
Description:用于给驱动板下发蜂鸣器鸣叫指令

Others:
Log:20200611 初版
*************************************************/
#ifndef APP_BUZZ_DEAL_H
#define APP_BUZZ_DEAL_H

#ifdef __cplusplus
extern "C" {
#endif

/*include-------------------------------------------------------*/
#include <datatype.h>

/*define---------------------------------------------------*/
#define C_OVERERR_INV30MIN  1800     ///超时鸣叫间隔30min响一次

/*globle variable------------------------------------------*/
//extern xdata uint8_t g_Buzz_CMD;  //显示板下传的蜂鸣器鸣叫指令 
extern uint16_t g_OverErr_buz_Inv; //超时故障鸣叫间隔时间 
/*exported function---------------------------------------------*/
void warn_buzz_mainloop(void);

#ifdef __cplusplus
}
#endif

#endif

