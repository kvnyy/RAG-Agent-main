/**************************************************************************
 * Copyright	: Chipsun CO.,Ltd 2024
 * File name	: drv_uart2.c
 * Author	 	: 黄小岩
 * Version	 	: V0.2
 * Created Date	: 2024/8/20
 * Function 	: UART2.串口驱动的配置
 * Description	: BYD.uart2
***************************************************************************/
/*-------------------------------------------------------------------------/
Version Record:
Update List:	V0.0 2020/12/28 (黄小岩)
1.初始模板版本创建.

Update List:	V0.1 2024/8/20 (黄小岩)
1.移植到当前项目.

**------------------------------------------------------------------------*/

/*include---------------------------------------------------*/
#include "drv_uart2.h"
#include "main.h"
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/


/*Global Variable-------------------------------------------*/
UART_HandleTypeDef UART2_InitStruct;

/*Function declare------------------------------------------*/
void User_UART2_Init(void);				// uart2.init
void user_UART2_MspInit(void);			// uart2.msp参数初始化

/*Function--------------------------------------------------*/
/*----------Start of program code----------*/

//==============================================================================//
/*
 *@Function		: void User_UART2_Init(void)
 *@Description	: uart2.init
 *Detailed		: uart2:[Txd2C-PD6,Rxd2C-PD5]
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//==============================================================================//
void User_UART2_Init(void)
{
    UART2_InitStruct.Instance = UART2;       // UART0/1/2/3/4
	
    UART2_InitStruct.Init.BaudRate = 9600;   // 2400/4800/9600/19200/38400/57600/115200
    UART2_InitStruct.Init.WordLength = UART_8DATAMOD;		// 8位.8/9字符长度
    UART2_InitStruct.Init.StopBits = UART_1STOPBIT;			// 1位.停止位
    UART2_InitStruct.Init.Parity = UART_PARITY_NONE;		// 无.奇偶检验
    UART2_InitStruct.Init.Mode = UART_MULTIDISABLE;			// 禁止.多处理器模式
    UART2_InitStruct.Init.DFilEn = UART_DFILDISABLE;		// 禁止.滤波使能
    UART2_InitStruct.Init.SleepEn = UART_SLEEPWAKE;			// 使能.睡眠唤醒
	
    if (HAL_UART_Init(&UART2_InitStruct) != HAL_OK)
    {
        Error_Handler();
    }
    
//    UART_Transmit_IT(&UART2_InitStruct);		// 使能.发送中断.TX
		
		CLEAR_BIT(UART2->CON2,UART_CON2_TXIEN);
}
//==============================================================================//
/*
 *@Function		: void user_UART2_MspInit(void)
 *@Description	: uart2.msp参数初始化
 *Detailed		: uart2.其他参数初始化
 *@param in		: none
 *@param		: 统一在HAL_UART_MspInit()中调用
 *@return		: none
 */
//==============================================================================//
void user_UART2_MspInit(void)
{
	/* UART2.时钟使能*/
	__HAL_RCC_UART2_CLK_ENABLE();
	
    /*GPIO模块 UART2.复用功能设置*/
//	GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART2_SEL = UART2_IO_PD0_1;		// 映射口
//	GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART2_SEL = UART2_IO_PD2_3;		// 映射口
//	GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART2_SEL = UART2_IO_PD5_6;		// 映射口
	GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART2_SEL = UART2_IO_PD7_5;		// 映射口
    
	GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART_EC = UNEXCHANGE;			// 禁止.管脚互换 (EXCHANGE-使能,UNEXCHANGE-禁止)
	GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART_EN = UART_2;				// 使能.UART2.模块
	
    HAL_GPIO_AF_Init(&GPIO_InitStruct);
    HAL_NVIC_SetPriority(UART2_IRQ, 0, 0);		//*中断优先级*//
    HAL_NVIC_EnableIRQ(UART2_IRQ);				//*中断使能*//
}

/*----------End of program code----------*/
