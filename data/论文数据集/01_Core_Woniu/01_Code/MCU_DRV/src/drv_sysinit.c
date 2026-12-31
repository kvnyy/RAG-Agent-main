/**************************************************************************
 * Copyright	: Chipsun CO.,Ltd 2024
 * File name	: drv_sysinit.c
 * Author	 	: 
 * Version	 	: V0.1
 * Created Date	: 2024/09/30
 * Function 	: 初始化各功能模块/变量
 * Description	: none
***************************************************************************/
/*include---------------------------------------------------*/
#include "drv_sysinit.h"
#include "drv_gpio.h"
#include "drv_uart.h"
#include "drv_pwm.h"
#include "drv_adc.h"
#include "cdc.h"
/*define----------------------------------------------------*/


/*Global Variable-------------------------------------------*/

/*Private Variable------------------------------------------*/

/*Function declare------------------------------------------*/


/*Function--------------------------------------------------*/
/*----------Start of program code----------*/

//==============================================================================//
/*
 *@Function		: void MCU_init(void)
 *@Description	: MCU.系统参数初始化
 *Detailed		: 配置MCU驱动模块
 *@param		: none
 */
//==============================================================================//
void MCU_init(void)
{
	SystemClock_Config();
	HAL_CFGCheck();     /* Engineering samples can be annotated, and batch generated chips can be used */
	User_WDT_Init();
	HAL_Init();
	
	__enable_irq();
}

//==============================================================================//
/*
 *@Function		: void Module_init(void)
 *@Description	: 初始化.各功能模块/变量
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//==============================================================================//
void Module_init(void)
{
	Led_io_init();
	Valve_io_init();
	Waterleak_vcc_init();
	Tds_io_init();
	TapLed_io_init();
	HiLowSw_io_init();
	DipSw_io_init();
	test_io_init();
	PWM0_init();
	ADC_init();
  #ifdef HAL_CDC_MODULE_ENABLED
	 #if SNS_NUM
			User_CDC_Init();
		#endif
	#endif 	
	//User_UART_Init();
	/*测试预留*/
	HAL_Delay(300);    // 等待3秒 ，避免芯片把SWD关闭，方便下次再次烧录
  /*测试预留*/	
	User_UART_comm_init();
}




