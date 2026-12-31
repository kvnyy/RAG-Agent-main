/*************************************************
Copyright: chipsun 2020
File name: api_bell_deal.h
Author: 
Version: V00
Description:蜂鸣器美音功能

Others:
Log:20200611 初版
*************************************************/
#ifndef API_BELL_DEAL_H
#define API_BELL_DEAL_H
/*include--------------------------------------------------*/
#include "..\MCU_DRV\inc\drv_pwm0.h"

/*define---------------------------------------------------*/
#define C_BELLTIMEBASE_MS  10             //10MS时机
#define C_BELLCYCLE_207K   2700           //蜂鸣器2.7K的频率
#define C_BELLCYCLE_4K   4000             //蜂鸣器4K的频率
#define C_BELLCYCLE_306K   3605           //蜂鸣器3.6K的频率
#define C_BELLCYCLE_303K   3348           //蜂鸣器3.3K的频率

/*蜂鸣器声音类型*/
enum{
	C_BEEP_NONE = 0,      //没有声音
	C_BEEP_RISETUNE,      //声调美音
  C_BEEP_DOWNTUNE,      //降调美音	
  C_BEEP_ONESHORTTUNE,  //单声短美音
  C_BEEP_NOMALTUNE,     //没有美音，正常音  	
};

/*美音的一些时间参数*/
#define C_MEIYIN_STIME   80       //单美音的尾音时间,80*10ms

/*globle variable------------------------------------------*/
extern xdata uint8_t g_Beep_type; //蜂鸣器鸣叫声音类型
/*globle bit-----------------------------------------------*/

/*exported function----------------------------------------*/
//void BeepConfig_fun(uint16_t beepontime,uint16_t beepofftime,uint8_t beepnumber);
void BeepTypeContorl_mainloop(void);

#endif

