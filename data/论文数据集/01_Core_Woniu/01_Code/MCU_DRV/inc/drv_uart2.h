/**************************************************************************
 * Copyright	: Chipsun CO.,Ltd 2024
 * File name	: drv_uart2.h
 * Author	 	: 黄小岩
 * Version	 	: V0.1
 * Created Date	: 2024/8/20
 * Function 	: UART2.串口驱动的配置
 * Description	: BYD.uart2
***************************************************************************/
/*Define to prevent recursive inclusion---------------------*/
#ifndef __DRV_UART2_H__
#define __DRV_UART2_H__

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
extern	UART_HandleTypeDef UART2_InitStruct;

/*Function declare------------------------------------------*/
extern	void User_UART2_Init(void);				// uart2.init
extern	void user_UART2_MspInit(void);			// uart2.msp参数初始化

/*----------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif
