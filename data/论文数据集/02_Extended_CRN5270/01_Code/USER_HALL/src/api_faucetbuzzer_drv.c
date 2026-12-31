/*************************************************
Copyright: chipsun 2020
File name: pwmbuzz_drv.c
Author: 
Version: V00
Description:蜂鸣器鸣叫驱动

Others:
Log:20200611 初版
*************************************************/
/*include-------------------------------------------------*/
#include "..\USER_HALL\inc\api_faucetbuzzer_drv.h"
#include "..\USER_HALL\inc\api_faucet_protocol.h"

/*define--------------------------------------------------*/


/*private variable----------------------------------------*/
static xdata uint8_t s_faucetBuzz_Time_cnt = 0;  //蜂鸣器计时
static xdata uint8_t s_faucetBuzzCFG_OnTime = 0; //蜂鸣器响的时间，n*0.1S
static xdata uint8_t s_faucetBuzzCFG_OffTime = 0;//蜂鸣器不响的时间，n*0.1S
static xdata uint8_t s_faucetBuzzCFG_Cnt = 0;    //蜂鸣器响的次数 

/*function------------------------------------------------*/

/*
*@description:强制清除鸣叫的时间，以便于新的鸣叫参数能够被执行
*/
void faucet_BuzzPar_Clr_fun(void)
{
	s_faucetBuzzCFG_Cnt = 0;
	//g_Buzzer_EN = 0;
}

/*
*@description:蜂鸣器配置程序
*@param:beeon_t(0~255)  : 蜂鸣器鸣叫的时间 beeon_t*0.1S
*@param:beeoff_t(0~255) : 蜂鸣器停止的时间 beeoff_t*0.1S
*@param:bee_count(0~255): 蜂鸣器鸣叫的次数 
*@return:none
};
*/
void faucet_BuzzConfig_fun(uint8_t beeon_t,uint8_t beeoff_t,uint8_t bee_count)
{
	if (s_faucetBuzzCFG_Cnt){
		return;
	}
	else{
		s_faucetBuzzCFG_OnTime = beeon_t;
		s_faucetBuzzCFG_OffTime = beeoff_t;
		s_faucetBuzzCFG_Cnt = bee_count;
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
void faucetBuzz_100ms_Drv(void)
{
	/*蜂鸣器鸣叫*/
	if (s_faucetBuzzCFG_Cnt){
		s_faucetBuzz_Time_cnt++;
		if (s_faucetBuzz_Time_cnt > (s_faucetBuzzCFG_OnTime + s_faucetBuzzCFG_OffTime)){
			s_faucetBuzz_Time_cnt = 0;
			s_faucetBuzzCFG_Cnt--;				
		}
		else if (s_faucetBuzz_Time_cnt <= s_faucetBuzzCFG_OnTime)
		{			
			g_Buzzer_EN = 1;
		}
		else
		{
			g_Buzzer_EN = 0;
		}
	}
}




