/**************************************************************************
 * Copyright	: Chipsun CO.,Ltd 2024
 * File name	: drv_pwm.h
 * Author	 	: 黄小岩
 * Version	 	: V0.1
 * Created Date	: 2024/8/21
 * Function 	: PWM初始化
 * Description	: 预置频率:PWM0-16KHz(BLDC马达),PWM1-4KHz(蜂鸣器),
***************************************************************************/
/*Define to prevent recursive inclusion---------------------*/
#ifndef __DRV_PWM_H__
#define __DRV_PWM_H__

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

/*Global Variable-------------------------------------------*/
extern	PWM0_HandleTypeDef PWM0_InitStruct;

extern	uint16_t g_PWM0_CycleSet_init;	// 周期.100%
extern	uint16_t g_PWM0_DutySet_init;	// 初始占空比

/*Function declare------------------------------------------*/
extern	void PWM0_init(void);				// pwm0.init
extern	void PWM0_config(void);				// pwm0.参数设置
extern	void PWM0_on(PWM0_HandleTypeDef *hpwm0);	// pwm0.开启
extern	void PWM0_off(PWM0_HandleTypeDef *hpwm0);	// pwm0.关闭
extern	void pwm0d_DutyRatio_set(PWM0_HandleTypeDef *hpwm0,uint16_t sPwm0d_rank);	// pwm0d.比率设置占空比
//extern	void pwm0e_DutyRank_set(PWM0_HandleTypeDef *hpwm0,uint16_t sPwm0e_rank);	// pwm0d.等级设置占空比

/*----------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif
