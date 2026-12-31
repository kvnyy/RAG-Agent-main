/*************************************************
Copyright: chipsun 2020
File name: key_operator.c
Author: 
Version: V00
Description:按键处理函数

Others:
Log:20200611 初版
*************************************************/
/*Include----------------------------------------*/
#include "..\USER_HALL\inc\time_base.h"
#include "..\USER_HALL\inc\api_pwmbuzz_drv.h"
#include "..\USER_APP\inc\app_key_deal.h"
#include "..\USER_APP\inc\app_work_statues.h"
#include "..\USER_APP\inc\app_filter_deal.h"
#include "..\USER_HALL\inc\api_uart_protocol.h"
#include "..\USER_APP\inc\app_error_deal.h"
#include "..\USER_APP\inc\app_buzz_deal.h"
#include "..\USER_APP\inc\app_factory_test.h"
#include "..\USER_HALL\inc\jdjz_protocol.h"
/*Private define---------------------------------*/
#define KEYOPERATOR_MAINLOOP_TIME_MS    (10)                         //周期ms 

#define KEYONTIME_1s         (1000/KEYOPERATOR_MAINLOOP_TIME_MS)    //长按1s
#define KEYONTIME_2s         (2000/KEYOPERATOR_MAINLOOP_TIME_MS)    //长按1s
#define KEYONTIME_5s         (5000/KEYOPERATOR_MAINLOOP_TIME_MS) 	  //长按5S
#define KEYONTIME_10s        (10000/KEYOPERATOR_MAINLOOP_TIME_MS)   //长按10S
#define KEYONTIME_20s        (20000/KEYOPERATOR_MAINLOOP_TIME_MS)   //长按20S


/*globle variable--------------------------------*/
xdata uint8_t g_Reset_Opt = RESET_NONE;   //复位功能
xdata uint8_t g_KeyType = 0;     //按键类型
xdata uint8_t g_RstFilter_cmd = 0;   //复位指令
xdata uint8_t g_keyACCcmd = 0;       //按键操作寿命加速指令

/*厂测显示*/
xdata uint8_t g_Factory_en = 0;    //进厂测使能
xdata uint8_t g_Factory_step = 0;  //厂测显示步骤
/* Private variable --------------------------------------------------*/
//static xdata TimeDly_t s_keyoperator_TimeDly;  //
static xdata uint16_t s_ROCFkeyFiltertimer_count = 0; //RO+CF同时按下的时间计数
static xdata uint16_t s_CFkeyFiltertimer_count = 0;   //CF按键按下的时间计数
static xdata uint16_t s_MROkeyFiltertimer_count = 0;  //MRO按键按下的时间计数
static xdata uint16_t s_SETkeyFiltertimer_count = 0;  //CF按键按下的时间计数
static xdata uint16_t s_WIFIkeyFiltertimer_count = 0;  //WIFI按键按下的时间计数
static xdata uint16_t s_WIFISETkeyFiltertimer_count = 0;  //WIFI+SET按键按下的时间计数
static xdata uint16_t s_PowerOnTime_10s = KEYONTIME_10s;  //上电10S内
static xdata uint16_t s_Pumbonoff_20s = 0;     //通电 20S连续短按wifi按键10次，屏蔽
static xdata uint16_t s_NouseClr_10s = 0;     //上电10S后，10S内连续短按按键10
static xdata uint8_t s_ShieldProtect_cont = 0; //上电10S短按CF按键5次，屏蔽或开启泵超时 
static xdata uint8_t s_ShieldFreq_count = 0;//上电10S短按RO按键5次，屏蔽或开启泵超时
static xdata uint8_t s_ShieldClr_count = 0;//上电10S短按CB按键5次，屏蔽或开启泵超时
static xdata uint8_t s_AccCMD_cnt = 0;     //加速功能按键次数
static KEY_VALUE_T key_value_temp;  //按键值 

//static xdata uint16_t s_factset_time = 0; //恢复出厂设置的时间
//static xdata uint8_t s_factStep = 0; //恢复出厂设置的步序

bit F_factorysetvalid = 0; //
/*Private function----------------------------------------------------*/
void CFRO_keyscan_deal(void);
void WIFISET_keyscan_deal(void);
void CF_keyscan_deal(void);
void MRO_keyscan_deal(void);
void SET_keyscan_deal(void);
void WIFI_keyscan_deal(void);
/**
* Function       : key_operator_mainloop
* Description    : 按键操作
* Arguments      : none
* Return         : none
*/
void key_operator_mainloop(void)
{
//	if (TimeDly_ms(&s_keyoperator_TimeDly,KEYOPERATOR_MAINLOOP_TIME_MS) == 1){	
		/*按键*/
		key_value_temp = GetkeyValue_fun();
		if ((g_Error_Flag & cf_Error_Work) || (g_KeyType & FACTORYSET_OK)){
			/*恢复出厂和故障时按键不操作*/
			key_value_temp = KEYVALUE_NOTHING;
		}		
		/*上电10S计时*/
		if (s_PowerOnTime_10s){
			s_PowerOnTime_10s--;
		}
		/*频繁启停20S*/
		if(s_ShieldFreq_count)
		{//有在短按当中
			s_Pumbonoff_20s++;
			if (s_Pumbonoff_20s >= KEYONTIME_20s)
			{//通电状态下20S连续短按
				s_Pumbonoff_20s = 0;
				s_ShieldFreq_count = 0;
			}
		}
		else
		{//通电状态下20S连续短按
			s_Pumbonoff_20s = 0;
		}
		/*10S内连续按住按键10次*/
		if(s_ShieldClr_count)
		{//有在短按当中
			s_NouseClr_10s++;
			if (s_NouseClr_10s >= KEYONTIME_10s)
			{//通电状态下10S连续短按
				s_NouseClr_10s = 0;
				s_ShieldClr_count = 0;
			}
		}
		else
		{//通电状态下10S连续短按
			s_NouseClr_10s = 0;
		}
    		
		WIFISET_keyscan_deal();
		CFRO_keyscan_deal();
		CF_keyscan_deal();
		MRO_keyscan_deal();
		SET_keyscan_deal();
    WIFI_keyscan_deal();		
//	}

    /*按键操作加速*/
		if (g_keyACCcmd & C_Disp_AccT)
		{//按键时间加速
			g_FilterAcc_CMD |= C_Disp_AccT;
		}
		if (g_keyACCcmd & C_Disp_AccF)
		{//按键流量加速
			g_FilterAcc_CMD |= C_Disp_AccF;
		}
		
		if((g_FilterAcc_CMD & C_Disp_AccT) == C_Disp_AccT){
			if (!f_T_Acc_CMD){
				g_F1.sec = 0;
				g_F2.sec = 0;	
				f_T_Acc_CMD = 1;
			}
		}
		
		if((g_FilterAcc_CMD & C_Disp_AccF) == C_Disp_AccF){
			if (!f_F_Acc_CMD){
				g_F1.Liter = 0;
				g_F2.Liter = 0;	
				f_F_Acc_CMD = 1;
			}
		}		
		
}

/**
* Function       : WIFISET_keyscan_deal
* Description    : WIFI+SET同时按下
* Arguments      : none
* Return         : none
*/
void WIFISET_keyscan_deal(void)
{
	/*WIFI+SET按键*/
	if (key_value_temp == KEYVALUE_WIFISET){
		/*按键按下*/
    if (s_WIFISETkeyFiltertimer_count == 3)
		{
			BuzzConfig_fun(1,1,1);
		}
		if (s_PowerOnTime_10s){
			F_factorysetvalid = 1;
		}
		if (F_factorysetvalid){
			/*上电长按10S，恢复出厂设置*/
			if (s_WIFISETkeyFiltertimer_count == KEYONTIME_10s){
				F_factorysetvalid = 0;
				s_PowerOnTime_10s = 0;
				g_KeyType |= FACTORYSET_OK;
				g_RstFilter_cmd |= C_RST_ALL_FILTER;
				BuzzConfig_fun(30,1,1);
				g_McuTxCmd_L.bits.b_WifiReset_s = 1;
			}
		}
    		
		if(s_WIFISETkeyFiltertimer_count >= KEYONTIME_10s)
			s_WIFISETkeyFiltertimer_count = (KEYONTIME_10s+4);			// 防止重复处理
		else
			s_WIFISETkeyFiltertimer_count++;	
	}
	else{
		/*按键松开*/
		if ((s_WIFISETkeyFiltertimer_count > 3) && (s_WIFISETkeyFiltertimer_count <= KEYONTIME_1s)){              				
				
			}	
		 s_WIFISETkeyFiltertimer_count = 0;	
		}				
}
/**
* Function       : ROCF_keyscan_deal
* Description    : ROCB同时按下
* Arguments      : none
* Return         : none
*/
void CFRO_keyscan_deal(void)
{
	/*CF+RO按键*/
	if (key_value_temp == KEYVALUE_ROCF){
		/*按键按下*/
    if (s_ROCFkeyFiltertimer_count == 3)
		{
			BuzzConfig_fun(1,1,1);
		}
    if (s_ROCFkeyFiltertimer_count == KEYONTIME_5s)
		{//长按5S跳过冲洗
			g_KeyType |= SKIPWASH_OK;
			BuzzConfig_fun(20,1,1);
		}			
//		if (s_PowerOnTime_10s){
//			F_factorysetvalid = 1;
//		}
//		if (F_factorysetvalid){
//			/*上电长按10S，恢复出厂设置*/
//			if (s_ROCBkeyFiltertimer_count == KEYONTIME_5s){
//				F_factorysetvalid = 0;
//				s_PowerOnTime_10s = 0;

//			}
//		}		
		if(s_ROCFkeyFiltertimer_count >= KEYONTIME_5s)
			s_ROCFkeyFiltertimer_count = (KEYONTIME_5s+4);			// 防止重复处理
		else
			s_ROCFkeyFiltertimer_count++;	
	}
	else{
		/*按键松开*/
		if ((s_ROCFkeyFiltertimer_count > 3) && (s_ROCFkeyFiltertimer_count <= KEYONTIME_1s)){              				
				
			}	
		    s_ROCFkeyFiltertimer_count = 0;	
		}			
}


/**
* Function       : CF_keyscan_deal
* Description    : CF按键动作处理函数
* Arguments      : none
* Return         : none
*/
void CF_keyscan_deal(void)
{
	/*CF按键*/
	if (key_value_temp == KEYVALUE_CF){
		/*按键按下*/
    if (s_CFkeyFiltertimer_count == 3)
		{
			BuzzConfig_fun(1,1,1);
		}		
		if (s_CFkeyFiltertimer_count == KEYONTIME_5s){
			/*长按5S*/      
			g_Reset_Opt = RESET_CF;
			g_RstFilter_cmd |= C_RST_CF_FILTER;			
		}					
		if(s_CFkeyFiltertimer_count >= KEYONTIME_5s)
			s_CFkeyFiltertimer_count = (KEYONTIME_5s+4);			// 防止重复处理
		else
			s_CFkeyFiltertimer_count++;	
	}
	else{
		/*按键松开*/
		if ((s_CFkeyFiltertimer_count > 3) && (s_CFkeyFiltertimer_count <= KEYONTIME_1s)){						
			if (g_factory_en_f)				
			{//
				if (g_Autufactory_step == C_FACTEST_STP7)
				{//厂测下一步
					g_facK2_opt_f = 1;
				}				
			}			 
		}			
		s_CFkeyFiltertimer_count = 0;
	}	
}

/**
* Function       : MRO_keyscan_deal
* Description    : MRO按键动作处理函数
* Arguments      : none
* Return         : none
*/
void MRO_keyscan_deal(void)
{
	/*MRO按键*/
	if (key_value_temp == KEYVALUE_RO){
		if (s_MROkeyFiltertimer_count == 3)
		{
			BuzzConfig_fun(1,1,1);
		}
		
		if (s_MROkeyFiltertimer_count == KEYONTIME_5s){
			/*长按5S*/
			g_Reset_Opt = RESET_RO;
			g_RstFilter_cmd |= C_RST_RO_FILTER;					
		}
		
		if (s_MROkeyFiltertimer_count >= KEYONTIME_5s)
			s_MROkeyFiltertimer_count = KEYONTIME_5s + 4;
		else s_MROkeyFiltertimer_count++;
	}
	else {
		/*按键松开*/
		if ((s_MROkeyFiltertimer_count > 3) & (s_MROkeyFiltertimer_count < KEYONTIME_1s)){
			if (g_factory_en_f)				
			{//
				if (g_Autufactory_step == C_FACTEST_STP6)
				{//厂测下一步
					g_facK1_opt_f = 1;
				}				
			}
			else
			{
				if (s_PowerOnTime_10s)
				{
					s_AccCMD_cnt++;
				}				
			}
		}
		/*操作按键加速*/
    if (s_PowerOnTime_10s == 0)
		{
			if ((s_AccCMD_cnt >= 5) && (s_AccCMD_cnt <= 9))
      {//时间加速
				g_keyACCcmd |= C_Disp_AccT;
				BuzzConfig_fun(3,10,5);				
			}
      else if (s_AccCMD_cnt >= 15)
			{//流量加速
				g_keyACCcmd |= C_Disp_AccF;
				BuzzConfig_fun(3,10,5);					
			}
      s_AccCMD_cnt = 0;			
		}		
		s_MROkeyFiltertimer_count = 0;
	}
}

/**
* Function       : SET_keyscan_deal
* Description    : SET按键动作处理函数
* Arguments      : none   s_SETkeyFiltertimer_count
* Return         : none
*/
void SET_keyscan_deal(void)
{
	/*MRO按键*/
	if (key_value_temp == KEYVALUE_SET){
		if (s_SETkeyFiltertimer_count == 3)
		{
			BuzzConfig_fun(1,1,1);
		}
		
		if (s_PowerOnTime_10s == 0)
		{//上电10S之后
			if (s_SETkeyFiltertimer_count == KEYONTIME_10s){
				/*长按10S*//*屏蔽首杯鲜活水功能*/
				if (g_KeyType & SHIELDHOLYCLR_OK)
				{//开启
					g_KeyType &= ~SHIELDHOLYCLR_OK;
					BuzzConfig_fun(30,1,1);
				}
				else
				{//屏蔽
					g_KeyType |= SHIELDHOLYCLR_OK;
					BuzzConfig_fun(3,10,2);          					
				}				
			}			
		}
		
		if (s_SETkeyFiltertimer_count >= KEYONTIME_10s)
			s_SETkeyFiltertimer_count = KEYONTIME_10s + 4;
		else s_SETkeyFiltertimer_count++;
	}
	else {
		/*按键松开*/
		if ((s_SETkeyFiltertimer_count > 3) & (s_SETkeyFiltertimer_count < KEYONTIME_1s)){
			if (!g_factory_en_f)
			{
				if (s_PowerOnTime_10s){
					/*屏蔽泵超时*/
					s_ShieldProtect_cont++;
					if (s_ShieldProtect_cont >= 5)
					{
						BuzzPar_Clr_fun();
						if (g_KeyType & SHIELDPROTECT_OK){
							/*开启保护*/
							g_KeyType &= ~SHIELDPROTECT_OK;
							BuzzPar_Clr_fun();
							BuzzConfig_fun(30,1,1);
						}
						else
						{ //屏蔽超时保护
							g_KeyType |= SHIELDPROTECT_OK;
							BuzzPar_Clr_fun();
							BuzzConfig_fun(3,10,2);						
						}
						s_ShieldProtect_cont = 0;
						s_PowerOnTime_10s = 0;					
					}
				}
				else
				{//10S之后
						s_ShieldClr_count++;
						if (s_ShieldClr_count >= 10){
							/*简易生活水有效*/
							BuzzPar_Clr_fun();
							if (g_KeyType & SHIELDNOUSERCLR_OK){
								/*开启保护*/
								g_KeyType &= ~SHIELDNOUSERCLR_OK;
								BuzzConfig_fun(30,1,1);
							}
							else{
								/*屏蔽保护*/
								g_KeyType |= SHIELDNOUSERCLR_OK;
								BuzzConfig_fun(3,10,2);
							}			
							s_ShieldClr_count = 0;
							s_NouseClr_10s = 0;				
					}				
				}				
			}
      else 
      {
				if (g_Autufactory_step == C_FACTEST_STP8)
				{//厂测下一步
					g_facK3_opt_f = 1;
				}
			}				
		}			
		s_SETkeyFiltertimer_count = 0;
	}
}

/**
* Function       : WIFI_keyscan_deal
* Description    : WIFI按键动作处理函数
* Arguments      : none
* Return         : none
*/
void WIFI_keyscan_deal(void)
{
	/*WIFI按键*/
	if (key_value_temp == KEYVALUE_WIFI){
		if (s_WIFIkeyFiltertimer_count == 3)
		{
			BuzzConfig_fun(1,1,1);
		}

		if (s_WIFIkeyFiltertimer_count == KEYONTIME_5s){
			/*长按5S*//*配网*/
			g_McuTxCmd_L.bits.b_WifiCfg_s = 1;
			BuzzConfig_fun(5,1,1);	
		}			
		
		if (s_WIFIkeyFiltertimer_count >= KEYONTIME_5s)
			s_WIFIkeyFiltertimer_count = KEYONTIME_5s + 4;
		else s_WIFIkeyFiltertimer_count++;
	}
	else {
		/*按键松开*/
		if ((s_WIFIkeyFiltertimer_count > 3) & (s_WIFIkeyFiltertimer_count < KEYONTIME_1s)){
			if (!g_factory_en_f)
			{
//					/*屏蔽频繁启停*/
//					s_ShieldFreq_count++;
//					if (s_ShieldFreq_count >= 10){
//						/*屏蔽泵频繁启停有效*/
//						BuzzPar_Clr_fun();
//						if (g_KeyType & SHIELDFREQONOFF_OK){
//							/*开启保护*/
//							g_KeyType &= ~SHIELDFREQONOFF_OK;
//							BuzzConfig_fun(30,1,1);
//						}
//						else{
//							/*屏蔽保护*/
//							g_KeyType |= SHIELDFREQONOFF_OK;
//							BuzzConfig_fun(3,10,2);
//						}			
//						s_ShieldFreq_count = 0;
//						s_Pumbonoff_20s = 0;				
//				}				
			}
			else
			{
				if (g_Autufactory_step == C_FACTEST_STP9)
				{//厂测下一步
					g_facK4_opt_f = 1;
				}				
			}
	 }			
		s_WIFIkeyFiltertimer_count = 0;
	}	
}
