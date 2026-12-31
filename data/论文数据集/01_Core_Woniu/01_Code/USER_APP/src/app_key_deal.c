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
#include "api_pwmbuzz_drv.h"
#include "app_key_deal.h"
#include "app_work_statues.h"
#include "app_filter_deal.h"
#include "app_error_deal.h"
#include "app_ui_display.h"
#include "api_uart_protocol.h"
#include "api_canane_wifi_protocol.h"
#include "drv_uart0.h"
#include "api_hf_lpt262.h"
/*Private define---------------------------------*/
#define KEYOPERATOR_MAINLOOP_TIME_MS (10) // 周期ms

#define KEYONTIME_1s (1000 / KEYOPERATOR_MAINLOOP_TIME_MS)	 // 长按1s
#define KEYONTIME_2s (2000 / KEYOPERATOR_MAINLOOP_TIME_MS)	 // 长按3s
#define KEYONTIME_3s (3000 / KEYOPERATOR_MAINLOOP_TIME_MS)	 // 长按3s
#define KEYONTIME_5s (5000 / KEYOPERATOR_MAINLOOP_TIME_MS)	 // 长按5S
#define KEYONTIME_8s (8000 / KEYOPERATOR_MAINLOOP_TIME_MS)	 // 长按8S
#define KEYONTIME_10s (10000 / KEYOPERATOR_MAINLOOP_TIME_MS) // 长按10S

/*globle variable--------------------------------*/
uint8_t g_Reset_Opt = RESET_NONE; // 复位功能
uint8_t g_KeyType = 0;			  // 按键类型
uint8_t g_RstFilter_cmd = 0;	  // 复位指令

/* Private variable --------------------------------------------------*/
// static xdata TimeDly_t s_keyoperator_TimeDly;  //
static uint16_t s_RSTkeyFiltertimer_count = 0; // 复位按键按下的时间计数
static uint16_t s_OPTkeyFiltertimer_count = 0; // 选择按键按下的时间计数
static uint16_t s_MuxkeyFiltertimer_count = 0; // 复合按键按下的时间计数

static uint16_t s_PowerOnTime_10s = KEYONTIME_10s; // 上电10S内
static uint16_t s_QuitRstMode_t = 0;			   // 退出复位选择模式
static KEY_VALUE_T key_value_temp;				   // 按键值

static uint16_t s_CananFactest_time = 0;	   // 开能整机测试的时间
static uint16_t s_CananFactest_step_delay = 0; // 开能整机测试的时候到按键同时按下的时候要延时的时间，防止同时按的时候，先触发到单按键
static uint8_t s_CananFacStep = 0;			   // 恢复出厂设置的步序

uint8_t F_factorysetvalid = 0; //

/*Private function----------------------------------------------------*/
void RST_keyscan_deal(void);
void OPT_keyscan_deal(void);
void Mux_keyscan_deal(void);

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

	if ((!g_work_usr_flag.bits.g_f_pw_startwork))
	{ // 上电3S，按键不工作
		key_value_temp = KEYVALUE_NOTHING;
	}

	/*上电10S计时*/
	if (s_PowerOnTime_10s)
	{
		s_PowerOnTime_10s--;
	}
	//		else
	//		{
	//			if (!g_allother_usr_flag.bits.g_f_wifinocnn_work_en)
	//			{
	//				s_CananFacStep = 0;
	//				s_CananFactest_step_delay = 0;
	//				s_CananFactest_time = 0;
	//			}
	//		}
	/**/
	if (s_CananFactest_time)
	{ //
		s_CananFactest_time--;
	}
	else
	{
		s_CananFacStep = 0;
		s_CananFactest_step_delay = 0;
	}

	if (s_CananFactest_step_delay)
	{ // 给长按可能触碰到的短按延时
		s_CananFactest_step_delay--;
	}
	/*退出复位模式计时*/
	if (s_QuitRstMode_t)
	{
		s_QuitRstMode_t--;
		if (s_QuitRstMode_t == 0)
		{ // 退出复位模式
			g_Reset_Opt = RESET_NONE;
		}
		g_IDLdelay_Time = WITETOIDLE_TIME;
	}
	Mux_keyscan_deal();
	RST_keyscan_deal();
	OPT_keyscan_deal();
}

/**
 * Function       : RST_keyscan_deal
 * Description    : 复位按键动作处理函数
 * Arguments      : none
 * Return         : none
 */
void RST_keyscan_deal(void)
{
	/*复位按键*/
	if (key_value_temp == KEYVALUE_RST)
	{
		/*按键按下*/
		g_IDLdelay_Time = WITETOIDLE_TIME;
		if (s_RSTkeyFiltertimer_count == KEYONTIME_3s)
		{
			/*长按3S*/
			// // lz测试阶段，长按之后重置网络
			// if (hf_model_reset)
			// 	hf_model_reset();

			switch (g_Reset_Opt)
			{
			case RESET_NONE:
				g_Reset_Opt = RESET_CF;
				s_QuitRstMode_t = KEYONTIME_10s;
				BuzzConfig_fun(1, 1, 1);
				break;
			case RESET_CF:
				g_RstFilter_cmd |= C_RST_CF_FILTER;
				BuzzConfig_fun(1, 1, 2);
				g_Reset_Opt = RESET_NONE;
				break;
			case RESET_RO:
				g_RstFilter_cmd |= C_RST_RO_FILTER;
				BuzzConfig_fun(1, 1, 2);
				g_Reset_Opt = RESET_NONE;
				break;
			default:
				break;
			}
		}	
		if (s_RSTkeyFiltertimer_count >= KEYONTIME_3s)
			s_RSTkeyFiltertimer_count = (KEYONTIME_3s + 4); // 防止重复处理
		else
			s_RSTkeyFiltertimer_count++;
	}
	else
	{
		/*按键松开*/
		if ((s_RSTkeyFiltertimer_count > 3) && (s_RSTkeyFiltertimer_count <= KEYONTIME_1s))
		{
			if (s_CananFacStep == 1)
			{
				s_CananFacStep = 2;
				s_CananFactest_time = KEYONTIME_5s;
				s_CananFactest_step_delay = KEYONTIME_1s;
			}
			else
			{
				if (s_CananFactest_step_delay == 0)
					s_CananFacStep = 0;
			}
			BuzzConfig_fun(1, 1, 1);
		}
		s_RSTkeyFiltertimer_count = 0;
	}
}

/**
 * Function       : OPT_keyscan_deal
 * Description    : 选择按键动作处理函数
 * Arguments      : none
 * Return         : none
 */
void OPT_keyscan_deal(void)
{
	if (key_value_temp == KEYVALUE_OPT)
	{
		/*选择按键*/
		g_IDLdelay_Time = WITETOIDLE_TIME;
		if (s_OPTkeyFiltertimer_count >= KEYONTIME_8s)
		{
			s_OPTkeyFiltertimer_count = KEYONTIME_8s + 4;
			// wifi 配网模式
			if (!g_wifi_usr_extfalg.bits.b_wf_reset)
			{
				g_wifi_usr_extfalg.bits.b_wf_reset = 1;
			}
		}
			
		else
			s_OPTkeyFiltertimer_count++;
	}
	else
	{
		/*按键松开*/
		if ((s_OPTkeyFiltertimer_count > 3) & (s_OPTkeyFiltertimer_count < KEYONTIME_1s))
		{
			if (g_Reset_Opt == RESET_CF)
			{ // 复位滤芯选择
				g_Reset_Opt = RESET_RO;
				s_QuitRstMode_t = KEYONTIME_10s;
			}
			else if (g_Reset_Opt == RESET_RO)
			{
				g_Reset_Opt = RESET_CF;
				s_QuitRstMode_t = KEYONTIME_10s;
			}
			BuzzConfig_fun(1, 1, 1);
			/*客户按键操作不联网也能整机测试*/
			if (s_CananFacStep == 0) // 选择 -> 复位 -> 组合键
			{
				s_CananFacStep = 1;
				s_CananFactest_time = KEYONTIME_2s;
			}
			else
			{
				if (s_CananFactest_step_delay == 0)
				{
					s_CananFacStep = 0;
				}
			}
		}
			
		s_OPTkeyFiltertimer_count = 0;
	}
}
/**
 * Function       : Mux_keyscan_deal
 * Description    : 复合选择按键动作处理函数
 * Arguments      : none
 * Return         : none
 */
void Mux_keyscan_deal(void)
{
	if (key_value_temp == KEYVALUE_MUX)
	{
		/*选择按键*/
		g_IDLdelay_Time = WITETOIDLE_TIME;
		if (s_MuxkeyFiltertimer_count == KEYONTIME_3s)
		{
			// 不在厂测小板上
			if (g_TestMode_Step != C_FacTest_UA)
			{
				if (s_CananFacStep == 2)  // 选择 -> 复位 -> 组合键
				{ // 产线测试屏蔽wifi没有连接整机不工作
					s_CananFacStep = 0;
					s_CananFactest_step_delay = 0;
					s_CananFactest_time = 0;
					g_wf_ackcmd_L.bits.b_mcuwifcfg_ask = 1;

					// wifi模块厂测模式
					if (!g_wifi_usr_extfalg.bits.b_wf_infactorymode)
					{
						BuzzConfig_fun(10, 1, 3);
						g_wifi_usr_extfalg.bits.b_wf_infactorymode = 1;
					}
				}
				else
				{
					if ((g_State_Work == C_WorkState_RstFClrB) || (g_State_Work == C_WorkState_ForceFClrD))
					{ // 是否在冲洗中
						g_FilterClrTimer = 0;
						g_Force_ClrTimer = 0;
					}
					else
					{ // 手动冲洗18S
						g_FilterClrTimer = C_Fresh_CLRTime;
					}
					BuzzConfig_fun(1, 1, 1);
				}

				/*测试用*/
				//User_Swd_enable();
			}
			else
			{ // 厂测
				g_work_usr_flag.bits.g_f_factory_en = ~g_work_usr_flag.bits.g_f_factory_en;
				g_RstFilter_cmd = C_RST_ALL_FILTER;
				BuzzConfig_fun(10, 1, 1);
				if (!g_work_usr_flag.bits.g_f_factory_en)
				{
					User_Swd_enable();
				}
			}
		}
		if (s_MuxkeyFiltertimer_count >= KEYONTIME_3s)
			s_MuxkeyFiltertimer_count = KEYONTIME_3s + 4;
		else
			s_MuxkeyFiltertimer_count++;
	}
	else
	{
		/*按键松开*/
		if ((s_MuxkeyFiltertimer_count > 3) & (s_MuxkeyFiltertimer_count < KEYONTIME_1s))
		{
			BuzzConfig_fun(1, 1, 1);
		}
		s_MuxkeyFiltertimer_count = 0;
	}
}
