/**************************************************************************
 * Copyright	: Chipsun CO.,Ltd 2024
 * File name	: drv_gpio.h
 * Author	 	: 
 * Version	 	: V0.1
 * Created Date	: 2024/8/20
 * Function 	: GPIO初始化
 * Description	: 负载输出:LED灯、泵、阀、开关.
***************************************************************************/
#ifndef _DRV_GPIO_H_
#define _DRV_GPIO_H_

#ifdef __cplusplus
extern "C" {
#endif

/*include ---------------------------------------------------------------*/
#include "bf7807amxx_hal.h"
#include "bf7807amxx_it.h"
#include "bf7807amxx_init.h"
#include <string.h>
	
/*define ----------------------------------------------------------------*/
/*LED灯 输出*/
/*制水灯*/
#define P_LED_WAT_B_PORT  GPIO_A					// 端口号
#define P_LED_WAT_B_PIN   GPIO_PIN_6				// 端口pin脚位
#define P_LED_WAT_B_OFF  HAL_GPIO_WritePin(&GPIO_InitStruct,P_LED_WAT_B_PORT,P_LED_WAT_B_PIN,GPIO_PIN_RESET)	// 关闭(低)
#define P_LED_WAT_B_ON   HAL_GPIO_WritePin(&GPIO_InitStruct,P_LED_WAT_B_PORT,P_LED_WAT_B_PIN,GPIO_PIN_SET)		// 开启(高)

#define P_LED_WAT_R_PORT  GPIO_A					// 端口号
#define P_LED_WAT_R_PIN   GPIO_PIN_5				// 端口pin脚位
#define P_LED_WAT_R_OFF  HAL_GPIO_WritePin(&GPIO_InitStruct,P_LED_WAT_R_PORT,P_LED_WAT_R_PIN,GPIO_PIN_RESET)	// 关闭(低)
#define P_LED_WAT_R_ON   HAL_GPIO_WritePin(&GPIO_InitStruct,P_LED_WAT_R_PORT,P_LED_WAT_R_PIN,GPIO_PIN_SET)		// 开启(高)	
/*滤芯寿命指示灯*/
#define P_LED_CF_B_PORT  GPIO_A					// 端口号
#define P_LED_CF_B_PIN   GPIO_PIN_8				// 端口pin脚位
#define P_LED_CF_B_OFF   HAL_GPIO_WritePin(&GPIO_InitStruct,P_LED_CF_B_PORT,P_LED_CF_B_PIN,GPIO_PIN_RESET)	// 关闭(低)
#define P_LED_CF_B_ON   HAL_GPIO_WritePin(&GPIO_InitStruct,P_LED_CF_B_PORT,P_LED_CF_B_PIN,GPIO_PIN_SET)		// 开启(高)

#define P_LED_CF_R_PORT  GPIO_A					// 端口号
#define P_LED_CF_R_PIN   GPIO_PIN_7				// 端口pin脚位
#define P_LED_CF_R_OFF   HAL_GPIO_WritePin(&GPIO_InitStruct,P_LED_CF_R_PORT,P_LED_CF_R_PIN,GPIO_PIN_RESET)	// 关闭(低)
#define P_LED_CF_R_ON   HAL_GPIO_WritePin(&GPIO_InitStruct,P_LED_CF_R_PORT,P_LED_CF_R_PIN,GPIO_PIN_SET)		// 开启(高)

#define P_LED_RO_B_PORT  GPIO_A					// 端口号
#define P_LED_RO_B_PIN   GPIO_PIN_11				// 端口pin脚位
#define P_LED_RO_B_OFF   HAL_GPIO_WritePin(&GPIO_InitStruct,P_LED_RO_B_PORT,P_LED_RO_B_PIN,GPIO_PIN_RESET)	// 关闭(低)
#define P_LED_RO_B_ON   HAL_GPIO_WritePin(&GPIO_InitStruct,P_LED_RO_B_PORT,P_LED_RO_B_PIN,GPIO_PIN_SET)		// 开启(高)

#define P_LED_RO_R_PORT  GPIO_A					// 端口号
#define P_LED_RO_R_PIN   GPIO_PIN_10				// 端口pin脚位
#define P_LED_RO_R_OFF   HAL_GPIO_WritePin(&GPIO_InitStruct,P_LED_RO_R_PORT,P_LED_RO_R_PIN,GPIO_PIN_RESET)	// 关闭(低)
#define P_LED_RO_R_ON   HAL_GPIO_WritePin(&GPIO_InitStruct,P_LED_RO_R_PORT,P_LED_RO_R_PIN,GPIO_PIN_SET)		// 开启(高)
/*故障指示灯*/
#define P_LED_ERR_B_PORT  GPIO_A					// 端口号
#define P_LED_ERR_B_PIN   GPIO_PIN_13				// 端口pin脚位
#define P_LED_ERR_B_OFF   HAL_GPIO_WritePin(&GPIO_InitStruct,P_LED_ERR_B_PORT,P_LED_ERR_B_PIN,GPIO_PIN_RESET)	// 关闭(低)
#define P_LED_ERR_B_ON    HAL_GPIO_WritePin(&GPIO_InitStruct,P_LED_ERR_B_PORT,P_LED_ERR_B_PIN,GPIO_PIN_SET)		// 开启(高)

#define P_LED_ERR_R_PORT  GPIO_A					// 端口号
#define P_LED_ERR_R_PIN   GPIO_PIN_12				// 端口pin脚位
#define P_LED_ERR_R_OFF   HAL_GPIO_WritePin(&GPIO_InitStruct,P_LED_ERR_R_PORT,P_LED_ERR_R_PIN,GPIO_PIN_RESET)	// 关闭(低)
#define P_LED_ERR_R_ON    HAL_GPIO_WritePin(&GPIO_InitStruct,P_LED_ERR_R_PORT,P_LED_ERR_R_PIN,GPIO_PIN_SET)		// 开启(高)

/*泵、阀、负载输出*/
#define P_RO_PUMP_PORT    GPIO_D					// 端口号
#define P_RO_PUMP_PIN   GPIO_PIN_2				// 端口pin脚位
#define P_RO_BUMP_OFF   HAL_GPIO_WritePin(&GPIO_InitStruct,P_RO_PUMP_PORT,P_RO_PUMP_PIN,GPIO_PIN_RESET)	// 关闭(低)
#define P_RO_BUMP_ON    HAL_GPIO_WritePin(&GPIO_InitStruct,P_RO_PUMP_PORT,P_RO_PUMP_PIN,GPIO_PIN_SET)		// 开启(高)

#define P_FLUSH_VALVE_PORT  GPIO_C					// 端口号
#define P_FLUSH_VALVE_PIN   GPIO_PIN_15		  // 端口pin脚位
#define P_FLUSH_VALVE_OFF   HAL_GPIO_WritePin(&GPIO_InitStruct,P_FLUSH_VALVE_PORT,P_FLUSH_VALVE_PIN,GPIO_PIN_RESET)	// 关闭(低)
#define P_FLUSH_VALVE_ON    HAL_GPIO_WritePin(&GPIO_InitStruct,P_FLUSH_VALVE_PORT,P_FLUSH_VALVE_PIN,GPIO_PIN_SET)		// 开启(高)

#define P_BREAK_VALVE_PORT  GPIO_C					// 端口号
#define P_BREAK_VALVE_PIN   GPIO_PIN_13			// 端口pin脚位
#define P_BREAK_VALVE_ON    HAL_GPIO_WritePin(&GPIO_InitStruct,P_BREAK_VALVE_PORT,P_BREAK_VALVE_PIN,GPIO_PIN_SET)	// 开启(高)
#define P_BREAK_VALVE_OFF   HAL_GPIO_WritePin(&GPIO_InitStruct,P_BREAK_VALVE_PORT,P_BREAK_VALVE_PIN,GPIO_PIN_RESET)// 关闭(低)
/*龙头灯输出*/
#define P_TAP_LED_ORG_PORT  GPIO_A					// 端口号
#define P_TAP_LED_ORG_PIN   GPIO_PIN_15				// 端口pin脚位
#define P_TAP_LED_ORG_H    HAL_GPIO_WritePin(&GPIO_InitStruct,P_TAP_LED_ORG_PORT,P_TAP_LED_ORG_PIN,GPIO_PIN_SET)		// 开启(高)
#define P_TAP_LED_ORG_L    HAL_GPIO_WritePin(&GPIO_InitStruct,P_TAP_LED_ORG_PORT,P_TAP_LED_ORG_PIN,GPIO_PIN_RESET)	// 关闭(低)

#define P_TAP_LED_BLUE_PORT  GPIO_B					// 端口号
#define P_TAP_LED_BLUE_PIN   GPIO_PIN_11			// 端口pin脚位
#define P_TAP_LED_BLUE_H    HAL_GPIO_WritePin(&GPIO_InitStruct,P_TAP_LED_BLUE_PORT,P_TAP_LED_BLUE_PIN,GPIO_PIN_SET)		// 开启(高)
#define P_TAP_LED_BLUE_L    HAL_GPIO_WritePin(&GPIO_InitStruct,P_TAP_LED_BLUE_PORT,P_TAP_LED_BLUE_PIN,GPIO_PIN_RESET)// 关闭(低)
/*test 输出*/
#define P_TEST_IO_PORT  GPIO_D					// 端口号
#define P_TEST_IO_PIN   GPIO_PIN_3			// 端口pin脚位
#define P_TEST_IO_H    HAL_GPIO_WritePin(&GPIO_InitStruct,P_TEST_IO_PORT,P_TEST_IO_PIN,GPIO_PIN_SET)	// 开启(高)
#define P_TEST_IO_L    HAL_GPIO_WritePin(&GPIO_InitStruct,P_TEST_IO_PORT,P_TEST_IO_PIN,GPIO_PIN_RESET)// 关闭(低)

/*漏保电源口输出*/
#define P_WATER_VCC_PORT  GPIO_C					// 端口号
#define P_WATER_VCC_PIN   GPIO_PIN_11			// 端口pin脚位
#define PWATERVCC_H  HAL_GPIO_WritePin(&GPIO_InitStruct,P_WATER_VCC_PORT,P_WATER_VCC_PIN,GPIO_PIN_SET)	// 开启(高)
#define PWATERVCC_L  HAL_GPIO_WritePin(&GPIO_InitStruct,P_WATER_VCC_PORT,P_WATER_VCC_PIN,GPIO_PIN_RESET)// 关闭(低)

/*纯水TDS的输出口 VCC*/
#define P_TDSOUT_VCC_PORT  GPIO_D					// 端口号
#define P_TDSOUT_VCC_PIN   GPIO_PIN_0			// 端口pin脚位
#define PTDSOUTVCC_H  HAL_GPIO_WritePin(&GPIO_InitStruct,P_TDSOUT_VCC_PORT,P_TDSOUT_VCC_PIN,GPIO_PIN_SET)	// 开启(高)
#define PTDSOUTVCC_L  HAL_GPIO_WritePin(&GPIO_InitStruct,P_TDSOUT_VCC_PORT,P_TDSOUT_VCC_PIN,GPIO_PIN_RESET)// 关闭(低)

/*纯水TDS的输出口 GND*/
#define P_TDSOUT_GND_PORT  GPIO_A					// 端口号
#define P_TDSOUT_GND_PIN   GPIO_PIN_2			// 端口pin脚位
#define PTDSOUTGND_H  HAL_GPIO_WritePin(&GPIO_InitStruct,P_TDSOUT_GND_PORT,P_TDSOUT_GND_PIN,GPIO_PIN_SET)	// 开启(高)
#define PTDSOUTGND_L  HAL_GPIO_WritePin(&GPIO_InitStruct,P_TDSOUT_GND_PORT,P_TDSOUT_GND_PIN,GPIO_PIN_RESET)// 关闭(低)

/*原水TDS的输出口 VCC*/
#define P_TDSIN_VCC_PORT  GPIO_D					// 端口号
#define P_TDSIN_VCC_PIN   GPIO_PIN_5			// 端口pin脚位
#define PTDSINVCC_H  HAL_GPIO_WritePin(&GPIO_InitStruct,P_TDSIN_VCC_PORT,P_TDSIN_VCC_PIN,GPIO_PIN_SET)	// 开启(高)
#define PTDSINVCC_L  HAL_GPIO_WritePin(&GPIO_InitStruct,P_TDSIN_VCC_PORT,P_TDSIN_VCC_PIN,GPIO_PIN_RESET)// 关闭(低)

/*原水TDS的输出口 GND*/
#define P_TDSIN_GND_PORT  GPIO_A					// 端口号
#define P_TDSIN_GND_PIN   GPIO_PIN_3			// 端口pin脚位
#define PTDSINGND_H  HAL_GPIO_WritePin(&GPIO_InitStruct,P_TDSIN_GND_PORT,P_TDSIN_GND_PIN,GPIO_PIN_SET)	// 开启(高)
#define PTDSINGND_L  HAL_GPIO_WritePin(&GPIO_InitStruct,P_TDSIN_GND_PORT,P_TDSIN_GND_PIN,GPIO_PIN_RESET)// 关闭(低)

/*龙头霍尔开关*/
#define P_TAP_LED_HALL_PORT  GPIO_B					// 端口号
#define P_TAP_LED_HALL_PIN   GPIO_PIN_9			// 端口pin脚位
#define P_TAP_LED_HALL_READ() HAL_GPIO_ReadPin(&GPIO_InitStruct,P_TAP_LED_HALL_PORT,P_TAP_LED_HALL_PIN)		// 读取端口.电平信号

/*高低压开关输入*/
#define P_HIGHTSW_CHK_PORT  GPIO_C         // 端口号
#define P_HIGHTSW_CHK_PIN   GPIO_PIN_14			// 端口pin脚位
#define P_HIGHTSW_CHK_READ() HAL_GPIO_ReadPin(&GPIO_InitStruct,P_HIGHTSW_CHK_PORT,P_HIGHTSW_CHK_PIN)		// 读取端口.电平信号

#define P_LOWSW_CHK_PORT  GPIO_C         // 端口号
#define P_LOWSW_CHK_PIN   GPIO_PIN_12			// 端口pin脚位
#define P_LOWSW_CHK_READ() HAL_GPIO_ReadPin(&GPIO_InitStruct,P_LOWSW_CHK_PORT,P_LOWSW_CHK_PIN)		// 读取端口.电平信号
/*DIP SW输入*/
#define P_DIP1_SW_PORT  GPIO_C         // 端口号
#define P_DIP1_SW_PIN   GPIO_PIN_8			// 端口pin脚位
#define P_DIP1_SW_READ() HAL_GPIO_ReadPin(&GPIO_InitStruct,P_DIP1_SW_PORT,P_DIP1_SW_PIN)		// 读取端口.电平信号

#define P_DIP2_SW_PORT  GPIO_C         // 端口号
#define P_DIP2_SW_PIN   GPIO_PIN_7			// 端口pin脚位
#define P_DIP2_SW_READ() HAL_GPIO_ReadPin(&GPIO_InitStruct,P_DIP2_SW_PORT,P_DIP2_SW_PIN)		// 读取端口.电平信号
/*Global Variable-------------------------------------------*/
extern GPIO_HandleTypeDef GPIO_InitStruct;

/*function--------------------------------------------------*/
extern void Led_io_init(void);
extern void Valve_io_init(void);
extern void Waterleak_vcc_init(void);
extern void TapLed_io_init(void);
extern void HiLowSw_io_init(void);
extern void DipSw_io_init(void);
extern void test_io_init(void);
extern void Tds_io_init(void);
#ifdef __cplusplus
}
#endif

#endif


