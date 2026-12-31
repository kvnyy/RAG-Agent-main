/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * <h2><center>Copyright (C) 2022, BYD Semiconductor Co.,Ltd All rights reserved 
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by BYD under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the 
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "bf7807amxx_hal.h"
#include "bf7807amxx_init.h"
#include "cdc.h"
#include "stdlib.h"
#include "stdio.h"
#include "gpio.h"
#include "iap_check.h"



/* Exported functions prototypes ---------------------------------------------*/
	
/* USER CODE BEGIN EFP */
	
extern void Error_Handler(void);
extern void assert_failed(uint8_t* file, uint32_t line);
	
/* USER CODE END EFP */
	

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */

/************************ Copyright (C) 2022, BYD Semiconductor Co.,Ltd All rights reserved *****END OF FILE****/
