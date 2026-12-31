/**************************************************************************
 * Copyright	: Chipsun CO.,Ltd 2024
 * File name	: drv_uart.c
 * Author	 	: 黄小岩
 * Version	 	: V0.1
 * Created Date	: 2024/8/20
 * Function 	: UART.串口驱动的配置
 * Description	: BYD.uart
***************************************************************************/
/*-------------------------------------------------------------------------/
Version Record:
Update List:	V0.0 2020/12/28 (黄小岩)
1.初始模板版本创建.

Update List:	V0.1 2024/8/20 (黄小岩)
1.移植到当前项目.

**------------------------------------------------------------------------*/

/*include---------------------------------------------------*/
#include "drv_uart.h"
#include "drv_uart0.h"
#include "drv_uart3.h"

/*----------------------------------------------------------*/

/*define----------------------------------------------------*/


/*Global Variable-------------------------------------------*/

/*Function declare------------------------------------------*/
// void HAL_UART_MspInit(UART_HandleTypeDef *huart);	// 外部已有弱声明.此处不需再次声明
void User_UART_comm_init(void);			// uart.comm.init

/*Function--------------------------------------------------*/
/*----------Start of program code----------*/

//==============================================================================//
/*
 *@Function		: void User_UART_comm_init(void)
 *@Description	: uart.comm.init
 *Detailed		: uart0~4 统一初始化
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//==============================================================================//
void User_UART_comm_init(void)
{
	User_UART0_Init();		// uart0.init
	User_UART3_Init();		// uart3.init	
	//User_Swd_enable();
}
//==============================================================================//
/*
 *@Function		: void HAL_UART_MspInit(UART_HandleTypeDef *huart)
 *@Description	: uart.msp参数初始化
 *Detailed		: uart.其他参数初始化
 *@param in		: none
 *@param		: bf7807amxx_hal_uart.c中有弱定义
 *@return		: none
 */
//==============================================================================//
/*HAL_UART_MspInit()函数用来设置UART相关的其他模块参数，在HAL_UART_Init()函数中被调用*/
void HAL_UART_MspInit(UART_HandleTypeDef *huart)
{
	if (huart->Instance == UART0)
	{
		user_UART0_MspInit();		// uart0.msp参数初始化
	}
//	else if (huart->Instance == UART1)
//	{
//		user_UART1_MspInit();		// uart1.msp参数初始化
//	}
//	if (huart->Instance == UART2)
//	{
//		user_UART2_MspInit();		// uart2.msp参数初始化
//	}
	else if (huart->Instance == UART3)
	{
		user_UART3_MspInit();		// uart3.msp参数初始化
	}
//	else if (huart->Instance == UART4)
//	{
//		user_UART4_MspInit();		// uart4.msp参数初始化
//	}
}

/*----------End of program code----------*/
