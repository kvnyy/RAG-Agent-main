/**
  ******************************************************************************
  * @file    main.c 
  * @author  BYD Smiconductor Appblication Team
  * @brief   Main program body
  ******************************************************************************
  * @attention
  *
  * THE PRESENT FIRMWARE WHICH IS FOR GUIDANCE ONLY AIMS AT PROVIDING CUSTOMERS
  * WITH CODING INFORMATION REGARDING THEIR PRODUCTS IN ORDER FOR THEM TO SAVE
  * TIME. AS A RESULT, BYD Semiconductor SHALL NOT BE HELD LIABLE FOR ANY
  * DIRECT, INDIRECT OR CONSEQUENTIAL DAMAGES WITH RESPECT TO ANY CLAIMS ARISING
  * FROM THE CONTENT OF SUCH FIRMWARE AND/OR THE USE MADE BY CUSTOMERS OF THE
  * CODING INFORMATION CONTAINED HEREIN IN CONNECTION WITH THEIR PRODUCTS.
  *
  * <h2><center>&copy; Copyright (C) 2022, BYD Semiconductor Co.,Ltd All rights reserved.</center></h2>
  ******************************************************************************
  */  

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "drv_sysinit.h"
#include "api_hlpress_sw.h"
#include "api_mix_io.h"
#include "api_pwmbuzz_drv.h"
#include "api_adctds.h"
#include "api_canane_wifi_protocol.h"
#include "api_uart_protocol.h"
#include "app_work_statues.h"
#include "app_ui_display.h"
#include "app_data_keep.h"
#include "app_buzz_deal.h"
#include "app_error_deal.h"
#include "app_filter_deal.h"
#include "app_key_deal.h"
#include "app_wifi_app.h"
#include "app_tds_cal.h"

/* Private function prototypes -----------------------------------------------*/
#ifdef __GNUC__
/* With GCC/RAISONANCE, small printf (option LD Linker->Libraries->Small printf
   set to 'Yes') calls __io_putchar() */
#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
#else

#define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
#endif /* __GNUC__ */

uint32_t s_sysclock_temp;

/* Private functions ---------------------------------------------------------*/

/**
  * @brief  Main program.
  * @param  None
  * @retval None
  */

int main(void)
{

	/*Set BOR and Periph clock enable */
	MCU_init();
	HAL_Delay(50);			// delay 50ms	
	Module_init();
	s_sysclock_temp = HAL_RCC_GetSysClockFreq();	
	Data_read_init();
//	BuzzConfig_fun(10,1,1); //改为联网后才能鸣叫
//	BuzzConfig_fun(50,1,1);
//	wifi_ram_init();
	
	Uart_WIFI_Init();
	/* Infinite loop */
	while (1)
	{
		HAL_WDT_SetTime(&WDT_InitStruct,WDT_TIME_SEL_2304MS);
    
		#ifdef HAL_CDC_MODULE_ENABLED
			#if SNS_NUM
				HAL_CDC_Set_Touch_Flag(&cdc_init);
			#endif
		#endif
		
		//10ms
		if (g_work_usr_flag.bits.g_f_10ms_timebase)
		{
			g_work_usr_flag.bits.g_f_10ms_timebase = 0;
			
			key_operator_mainloop();
			DIPSwScan_mainloop();
			SwScan_mainloop();
			TDS_ad_scan_mainloop();
			TDS_cal_mainloop();
			Error_Deal_mainloop();
			filterCal_mainloop();			
			WorkScan_mainloop();	
			Uart_Serve_mainloop();
			Uart_WIFI_Mainloop();
//      HAL_GPIO_TogglePin(&GPIO_InitStruct,P_TEST_IO_PORT,P_TEST_IO_PIN);		 
		}
		if (g_work_usr_flag.bits.g_f_100ms_timebase)
		{
			g_work_usr_flag.bits.g_f_100ms_timebase = 0;
			Idle_time_mainloop();
			LED_Display_mainloop();
			warn_buzz_mainloop();
			if ((g_FilterAcc_CMD & C_Disp_AccTF) == 0x00) 
			{//存储			
				Data_save_mainloop();	// 每100ms检测数据变化
			}
			//      HAL_GPIO_TogglePin(&GPIO_InitStruct,P_TEST_IO_PORT,P_TEST_IO_PIN);		 
		}
		if (g_work_usr_flag.bits.g_f_1s_timebase)
		{
			g_work_usr_flag.bits.g_f_1s_timebase = 0;
			/*滤芯使用时间累积*/
			g_F1.sec++;
			g_F2.sec++;			
			/* 泵工作时间累积计算 流量累积：每次霍尔/高压开关（打开水龙头）触发时,才计算流量 */
			if ((g_State_Work >=C_WorkState_Water) && (g_State_Work <= C_WorkState_HolidayClr))
			{//泵时间累积
				if (g_State_Work ==C_WorkState_Water) //制水状态下滤芯流量脉冲数才会计算
				{
					g_F1.Liter++;
					g_F2.Liter++;					
				}
				g_rawwater_pulse++;
			}
			/*鸣叫间隔*/
			if (g_Error_Flag & cf_Error1)
			{//超时故障鸣叫
				g_OverErr_buz_Inv++;
			}
			WorkTime_1S_callback();
		//      HAL_GPIO_TogglePin(&GPIO_InitStruct,P_TEST_IO_PORT,P_TEST_IO_PIN);			
		}				
	}
}
