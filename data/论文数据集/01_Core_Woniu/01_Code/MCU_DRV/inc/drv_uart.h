/**************************************************************************
 * Copyright	: Chipsun CO.,Ltd 2024
 * File name	: drv_uart.h
 * Author	 	: 黄小岩
 * Version	 	: V0.1
 * Created Date	: 2024/8/20
 * Function 	: 串口UART驱动的配置
 * Description	: BYD.uart.
***************************************************************************/
/*Define to prevent recursive inclusion---------------------*/
#ifndef __DRV_UART_H__
#define __DRV_UART_H__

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


/*Function declare------------------------------------------*/
extern	void User_UART_comm_init(void);			// uart.comm.init

/*----------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif
