/*************************************************
Copyright: chipsun 2023
File name: pwmbuzz_drv.c
Author: 
Version: V00
Description:蜂鸣器鸣叫驱动

Others:
Log:20200611 初版
*************************************************/
/*include-------------------------------------------------*/
#include "api_pwmbuzz_drv.h"

/*define--------------------------------------------------*/


/*private variable----------------------------------------*/
static uint8_t s_Buzz_Time_cnt = 0;  //蜂鸣器计时
static uint8_t s_BuzzCFG_OnTime = 0; //蜂鸣器响的时间，n*0.1S
static uint8_t s_BuzzCFG_OffTime = 0;//蜂鸣器不响的时间，n*0.1S
static uint8_t s_BuzzCFG_Cnt = 0;    //蜂鸣器响的次数 

/*function------------------------------------------------*/

/*
*@description:强制清除鸣叫的时间，以便于新的鸣叫参数能够被执行
*/
void BuzzPar_Clr_fun(void)
{
	s_BuzzCFG_Cnt = 0;
	s_Buzz_Time_cnt = 0;
	PWM0_off(&PWM0_InitStruct);
//	P_BUZ_OFF;
}

/*
*@description:蜂鸣器配置程序
*@param:beeon_t(0~255)  : 蜂鸣器鸣叫的时间 beeon_t*0.1S
*@param:beeoff_t(0~255) : 蜂鸣器停止的时间 beeoff_t*0.1S
*@param:bee_count(0~255): 蜂鸣器鸣叫的次数 
*@return:none
};
*/
void BuzzConfig_fun(uint8_t beeon_t,uint8_t beeoff_t,uint8_t bee_count)
{
	if (s_BuzzCFG_Cnt){
		return;
	}
	else{
		s_BuzzCFG_OnTime = beeon_t;
		s_BuzzCFG_OffTime = beeoff_t;
		s_BuzzCFG_Cnt = bee_count;
	}
}

/*
*@description:蜂鸣器鸣叫驱动,在主函数里面循环
*@param:none
*@param:none
*@param:none
*@return:none
};
*/
void Buzz_100ms_Drv(void)
{
	/*蜂鸣器鸣叫*/
	if (s_BuzzCFG_Cnt){
		s_Buzz_Time_cnt++;
		if (s_Buzz_Time_cnt > (s_BuzzCFG_OnTime + s_BuzzCFG_OffTime)){
			s_Buzz_Time_cnt = 0;
			s_BuzzCFG_Cnt--;				
		}
		else if (s_Buzz_Time_cnt <= s_BuzzCFG_OnTime){
//			P_BUZ_ON;
			PWM0_on(&PWM0_InitStruct);
		}
		else{
//			P_BUZ_OFF;
			PWM0_off(&PWM0_InitStruct);
		}
	}
}




