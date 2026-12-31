/**************************************************************************
 * Copyright	: Chipsun CO.,Ltd 2024
 * File name	: drv_adc.h
 * Author	 	: 
 * Version	 	: V0.1
 * Created Date	: 2024/8/21
 * Function 	: ADC初始化
 * Description	: 
***************************************************************************/
/*Define to prevent recursive inclusion---------------------*/
#ifndef __DRV_ADC_H__
#define __DRV_ADC_H__

#ifdef __cplusplus
extern "C" {
#endif

/*include---------------------------------------------------*/
#include "bf7807amxx_hal.h"
#include "bf7807amxx_it.h"
#include "bf7807amxx_init.h"
#include <string.h>

/*----------------------------------------------------------*/

/*define----------------------------------------------------*/
#define TDS_IN_EN   1          //定义原水TDS使能 
/*AD通道口配置*/
#define WATERLEAK_AD_PORT GPIO_C
#define WATERLEAK_AD_PIN  GPIO_PIN_10

#define TDSTEMPOUT_AD_PORT GPIO_D
#define TDSTEMPOUT_AD_PIN  GPIO_PIN_7

#define TDSOUT_AD_PORT GPIO_D
#define TDSOUT_AD_PIN  GPIO_PIN_1

#ifdef TDS_IN_EN
	#define TDSTEMPIN_AD_PORT GPIO_A
	#define TDSTEMPIN_AD_PIN  GPIO_PIN_1

	#define TDSIN_AD_PORT GPIO_D
	#define TDSIN_AD_PIN  GPIO_PIN_6
#endif
/*Global Variable-------------------------------------------*/
extern ADC_HandleTypeDef ADC_InitStruct;
/*Function declare------------------------------------------*/
extern void ADC_init(void);
/*----------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif

