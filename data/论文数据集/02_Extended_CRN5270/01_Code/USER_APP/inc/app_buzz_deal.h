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

/*include-------------------------------------------------------*/
#include <dataconfig.h>
#include <datatype.h>

/*define---------------------------------------------------*/
/*蜂鸣器鸣叫使能*/

/*globle variable------------------------------------------*/
//extern xdata uint8_t g_Buzz_CMD;  //显示板下传的蜂鸣器鸣叫指令 
/*exported function---------------------------------------------*/
void warn_buzz_mainloop(void);

#endif

