/**************************************************************************
 * Copyright	: Chipsun CO.,Ltd 2024
 * File name	: drv_uart3.h
 * Author	 	: 
 * Version	 	: V0.1
 * Created Date	: 2024/10/8
 * Function 	: UART3.串口驱动的配置
 * Description	: BYD.uart3
***************************************************************************/
/*Define to prevent recursive inclusion---------------------*/
#ifndef __DRV_UART3_H__
#define __DRV_UART3_H__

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
extern	UART_HandleTypeDef UART3_InitStruct;

/*Function declare------------------------------------------*/
extern	void User_UART3_Init(void);				// uart3.init
extern	void user_UART3_MspInit(void);			// uart3.msp参数初始化

/*----------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif
