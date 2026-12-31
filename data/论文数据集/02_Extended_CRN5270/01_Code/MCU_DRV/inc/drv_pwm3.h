/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2020
File name	: drv_pwm3.h
Author	 	: 黄小岩
Version	 	: V0.1
Created Date	：2021/02/03
Function 	: PWM2初始化
Description	: 预置2.7KHz频率.
***************************************************************************/

/*Define to prevent recursive inclusion---------------------*/
#ifndef _DRV_PWM3_H_
#define _DRV_PWM3_H_

/*include---------------------------------------------------*/
#include <dataconfig.h>
#include <datatype.h>
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/
#define PWM3_FREQ_SET	2700  //PWM1频率2.7K

/*Function declare------------------------------------------*/
void PWM3_Init(void);			//PWM1初始化,包括对应的IO口初始化
void PWM3_Set(uint32_t pwm_fre,uint8_t pwm_ratio); //PWM3参数设置
void PWM3_On(void); //PWM3打开
void PWM3_Off(void);//PWM3关闭
/*----------------------------------------------------------*/

#endif
