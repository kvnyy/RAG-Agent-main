/*************************************************
Copyright: chipsun 2020
File name: pwmbuzz_drv.h
Author: 
Version: V00
Description:蜂鸣器鸣叫驱动

Others:
Log:20200611 初版
*************************************************/
#ifndef FAUCETBUZZER_DRV_H
#define FAUCETBUZZER_DRV_H
/*include--------------------------------------------------*/
#include "..\MCU_DRV\inc\drv_pwm2.h"

/*define---------------------------------------------------*/

/*exported function----------------------------------------*/

/*
*@description:强制清除鸣叫的时间，以便于新的鸣叫参数能够被执行
*/
//void BuzzPar_Clr_fun(void);
extern void faucet_BuzzPar_Clr_fun(void);
/*
*@description:显示板上面的蜂鸣器配置程序
*@param:beeon_t(0~255)  : 蜂鸣器鸣叫的时间 beeon_t*0.1S
*@param:beeoff_t(0~255) : 蜂鸣器停止的时间 beeoff_t*0.1S
*@param:bee_count(0~255): 蜂鸣器鸣叫的次数 
*@return:none
};
*/
//void BuzzConfig_fun(uint8_t beeon_t,uint8_t beeoff_t,uint8_t bee_count);
extern void faucet_BuzzConfig_fun(uint8_t beeon_t,uint8_t beeoff_t,uint8_t bee_count);
/*
*@description:蜂鸣器鸣叫驱动,100ms的时基鸣叫
*@param:none
*@param:none
*@param:none
*@return:none
};
*/
//void Buzz_100ms_Drv(void);
extern void faucetBuzz_100ms_Drv(void);
#endif

