/**************************************************************************
 * Copyright	: Chipsun CO.,Ltd 2024
 * File name	: drv_uart2.h
 * Author	 	: 黄小岩
 * Version	 	: V0.1
 * Created Date	: 2024/8/20
 * Function 	: UART0.串口驱动的配置
 * Description	: BYD.uart0
***************************************************************************/
/*Define to prevent recursive inclusion---------------------*/
#ifndef __DRV_UART0_H__
#define __DRV_UART0_H__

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
extern	UART_HandleTypeDef UART0_InitStruct;
extern  GPIO_HandleTypeDef UART0_GPIO_InitStruct_pb13_pb12;
/*Function declare------------------------------------------*/
extern	void User_UART0_Init(void);				// uart2.init
extern	void user_UART0_MspInit(void);			// uart2.msp参数初始化
extern  void User_Swd_enable(void);       //将PB12-13映射回SW仿真口

/*----------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif
