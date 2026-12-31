/*************************************************
Copyright: chipsun 2020
File name: api_bell_deal.c
Author: 
Version: V00
Description:蜂鸣器美音功能

Others:
Log:
*************************************************/
/*include-------------------------------------------------*/
#include "..\USER_HALL\inc\api_bell_deal.h"
#include "..\USER_APP\inc\app_buzz_deal.h"
/*define--------------------------------------------------*/
#define C_BEEPTIMER_10MS   2             //5ms的时基

/*globle variable------------------------------------------*/
xdata uint8_t g_Beep_type = C_BEEP_NONE; //蜂鸣器鸣叫声音类型

/*globle bit------------------------------------------*/


/*private variable----------------------------------------*/
/*运行时间10ms*/
static xdata uint8_t s_Beep_10ms = 0;    //10m时基计时
/*正常音鸣叫配置*/
static xdata uint16_t s_BeepOn_time = 0; //蜂鸣器响的时间
static xdata uint16_t s_BeepOff_time = 0; //蜂鸣器停顿时间
static xdata uint8_t s_Beep_Number = 0;  //蜂鸣器鸣叫次数
static xdata uint16_t s_beep_count = 0;  //蜂鸣器鸣叫计时
static xdata uint8_t  s_beep_par = 0;    //取正常的蜂鸣器鸣叫参数
/*美音的鸣叫配置*/
static xdata uint8_t s_BeepMeiyin_timer = 0;//美音的鸣叫时间
static xdata uint32_t s_BeepMeiyin_cycle = 0;//美音的频率
static xdata uint8_t s_BeepMeiyin_duty = 0;//美音的占空比
/*local function------------------------------------------*/
void Meiyin_RiseTune(void);   //美音的升调函数
void Meiyin_DownTune(void);   //美音的降调函数
void Meiyin_OneTune(void);    //单美音函数

/*function------------------------------------------------*/
/**
*@ Description:普通蜂鸣器鸣叫的声音配置,调用一次
* @param req - none
* @param ind - none
* @return none
*/
//void BeepConfig_fun(uint16_t beepontime,uint16_t beepofftime,uint8_t beepnumber)
//{
//	if(s_Beep_Number == 0)
//	{//配置鸣叫的参数
//		s_BeepOn_time = beepontime;
//		s_BeepOff_time = beepofftime;
//		s_Beep_Number = beepnumber;
//	}
//}

/**
*@ Description:蜂鸣器鸣叫处理
* @param req - none
* @param ind - none
* @return none
*/
void BeepTypeContorl_mainloop(void)
{
	s_Beep_10ms++;
	if(s_Beep_10ms >= 2)
	{
		s_Beep_10ms = 0;
		if ((g_Beep_type >= C_BEEP_RISETUNE) && (g_Beep_type <= C_BEEP_ONESHORTTUNE))
		{
			s_BeepMeiyin_timer++;
		}
		else
		{
			s_BeepMeiyin_timer = 0;
		}
		/*解析鸣叫参数*/
		if (g_Buzz_CMD & C_BUZZ_EN)
		{//鸣叫指令有效
			g_Buzz_CMD &= ~C_BUZZ_EN;
			s_beep_par = g_Buzz_CMD;
			/*清参数*/
			s_Beep_Number = 0;
			s_beep_count = 0;
			s_BeepMeiyin_timer = 0;
			if (s_beep_par == C_MEIYIN_RISE)
			{//
				g_Beep_type = C_BEEP_RISETUNE;
			}
			else if (s_beep_par == C_MEIYIN_DOWN)
			{
				g_Beep_type = C_BEEP_DOWNTUNE;
			}			
			else if (s_beep_par == C_MEIYIN_ONE)
			{
				g_Beep_type = C_BEEP_ONESHORTTUNE;
			}
			else
			{
				g_Beep_type = C_BEEP_NOMALTUNE;
				s_BeepOn_time = g_BuzzTable[s_beep_par][0];
				s_BeepOff_time = g_BuzzTable[s_beep_par][1];
				s_Beep_Number = g_BuzzTable[s_beep_par][2];
			}
		}
		/*处理鸣叫*/
		if (g_Beep_type == C_BEEP_NOMALTUNE)
		{//正常鸣叫
			P_BZ_VCC_ON;  //开蜂鸣器电源
			PWM0_Set(C_BELLCYCLE_4K,50);		
			if (s_Beep_Number)
			{//蜂鸣器鸣叫次数
				s_beep_count++;
				if (s_beep_count >= (s_BeepOn_time + s_BeepOff_time))
				{
					s_beep_count = 0;
					s_Beep_Number--;
				}
				else if(s_beep_count <= s_BeepOn_time)
				{
					PWM0_On();
				}
				else
				{
					PWM0_Off();
				}
			}
			else
			{//鸣叫结束
				g_Beep_type = C_BEEP_NONE;
				PWM0_Off();
			}
		}
		else if(g_Beep_type == C_BEEP_NONE)
		{//没有声音
			/*清数据*/
			s_Beep_Number = 0;
			s_beep_count = 0;
			s_BeepMeiyin_timer = 0;
			/*关PWM*/
			PWM0_Off();
		}
		else
		{//美音	
			if (g_Beep_type == C_BEEP_RISETUNE)
			{//升调美音
				Meiyin_RiseTune();
			}
			else if(g_Beep_type == C_BEEP_DOWNTUNE)
			{//降调美音
				Meiyin_DownTune();
			}
			else
			{//单声美音
				Meiyin_OneTune();
			}
			if ((g_Beep_type >= C_BEEP_RISETUNE) && (g_Beep_type <= C_BEEP_ONESHORTTUNE))
			{
			  PWM0_Set(s_BeepMeiyin_cycle,s_BeepMeiyin_duty);
				PWM0_On();
			}
			else
			{
				PWM0_Off();     //关PWM
			}
		}
//			PB3 = ~PB3;		
	}
}

/**
*@ Description:美音的升调函数
* @param req - none
* @param ind - none
* @return none
*/
void Meiyin_RiseTune(void)
{
	if(s_BeepMeiyin_timer <= 1)
	{
		P_BZ_VCC_ON;     //开主音
    s_BeepMeiyin_cycle = C_BELLCYCLE_303K; //低频3.3K	
    s_BeepMeiyin_duty = 50;		
	}
	else if (s_BeepMeiyin_timer <= 11)
	{
		P_BZ_VCC_OFF;   //关主音 
	}
	else if (s_BeepMeiyin_timer <= 21)
	{
		P_BZ_VCC_ON;     //开主音
    s_BeepMeiyin_cycle = C_BELLCYCLE_306K; //低频3.6K	
    s_BeepMeiyin_duty = 50;			
	}
	else if (s_BeepMeiyin_timer <= 31)
	{
		P_BZ_VCC_OFF;   //关主音 
	}
	else if (s_BeepMeiyin_timer <= 41)
	{
    s_BeepMeiyin_cycle = C_BELLCYCLE_4K; //低频3.6K	
    s_BeepMeiyin_duty = 50;		
	}
	else if (s_BeepMeiyin_timer <= 51)
	{
		P_BZ_VCC_OFF;   //关主音 
	}
	else if (s_BeepMeiyin_timer > 90)
	{//关美音
		g_Beep_type = C_BEEP_NONE;//关美音
	}
}

/**
*@ Description:美音的降调函数
* @param req - none
* @param ind - none
* @return none
*/
void Meiyin_DownTune(void)
{
	if(s_BeepMeiyin_timer <= 1)
	{
		P_BZ_VCC_ON;     //开主音
		s_BeepMeiyin_cycle = C_BELLCYCLE_4K; //低频4K
    s_BeepMeiyin_duty = 50;		
	}
	else if (s_BeepMeiyin_timer <= 11)
	{
		P_BZ_VCC_OFF;   //关主音 
	}
	else if (s_BeepMeiyin_timer <= 21)
	{
		P_BZ_VCC_ON;     //开主音
    s_BeepMeiyin_cycle = C_BELLCYCLE_306K; //低频3.6K	
    s_BeepMeiyin_duty = 50;			
	}
	else if (s_BeepMeiyin_timer <= 31)
	{
		P_BZ_VCC_OFF;   //关主音 
	}
	else if (s_BeepMeiyin_timer <= 41)
	{
    s_BeepMeiyin_cycle = C_BELLCYCLE_303K; //低频3.3K	
    s_BeepMeiyin_duty = 50;		
	}
	else if (s_BeepMeiyin_timer <= 51)
	{
		P_BZ_VCC_OFF;   //关主音 
	}
	else if(s_BeepMeiyin_timer > 90)
	{//关美音
		g_Beep_type = C_BEEP_NONE;//关美音
	}	
}
/**
*@ Description:单美音函数
* @param req - none
* @param ind - none
* @return none
*/
void Meiyin_OneTune(void)
{
	if (s_BeepMeiyin_timer <= 2)
	{
		P_BZ_VCC_ON;     //开主音
		s_BeepMeiyin_cycle = C_BELLCYCLE_4K; //低频4K
    s_BeepMeiyin_duty = 50;		
	}
	else if (s_BeepMeiyin_timer <= C_MEIYIN_STIME)
	{
		P_BZ_VCC_OFF;   //关主音 
	}
	else
	{
		g_Beep_type = C_BEEP_NONE;//关美音		
	}
}