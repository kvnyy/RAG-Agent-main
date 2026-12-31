/**************************************************************************
 * Copyright	: Chipsun CO.,Ltd 2024
 * File name	: drv_uart4.h
 * Author	 	: 
 * Version	 	: V0.1
 * Created Date	: 2024/10/8
 * Function 	: UART4.串口驱动的配置
 * Description	: BYD.uart4
***************************************************************************/
/*Define to prevent recursive inclusion---------------------*/
#ifndef __DRV_UART4_H__
#define __DRV_UART4_H__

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
extern	UART_HandleTypeDef UART4_InitStruct;

/*Function declare------------------------------------------*/
extern	void User_UART4_Init(void);				// uart4.init
extern	void user_UART4_MspInit(void);			// uart4.msp参数初始化

/*----------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif
