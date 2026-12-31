/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2020
File name	: drv_pwm0.h
Author	 	: 
Version	 	: V0.1
Created Date	：2021/02/03
Function 	: PWM2初始化
Description	: 预置2.7KHz频率.
***************************************************************************/

/*Define to prevent recursive inclusion---------------------*/
#ifndef _DRV_PWM0_H_
#define _DRV_PWM0_H_

/*include---------------------------------------------------*/
#include <dataconfig.h>
#include <datatype.h>
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/
#define PWM0_FREQ_SET	2700  //PWM0频率2.7K

/*蜂鸣器电源控制*/
#define P_BZ_VCC  PB5               
#define P_BZ_VCC_ON  (PB5 = 0)     //蜂鸣器电源开
#define P_BZ_VCC_OFF  (PB5 = 1)    //蜂鸣器电源关
#define P_BZ_VCC_BIT  BIT5         //蜂鸣器电源口
/*Function declare------------------------------------------*/
void BZ_mcu_Init(void);			       //PWM0初始化,包括对应的IO口初始化
void PWM0_Set(uint32_t pwm_fre,uint8_t pwm_ratio); //PWM0参数设置
void PWM0_On(void); //PWM0打开
void PWM0_Off(void);//PWM0关闭
/*----------------------------------------------------------*/

#endif
