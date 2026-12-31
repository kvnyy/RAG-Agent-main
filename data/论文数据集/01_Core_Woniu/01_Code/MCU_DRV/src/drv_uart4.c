/**************************************************************************
 * Copyright	: Chipsun CO.,Ltd 2024
 * File name	: drv_uart4.c
 * Author	 	: 
 * Version	 	: V0.2
 * Created Date	: 2024/10/8
 * Function 	: UART4.串口驱动的配置
 * Description	: BYD.uart4
***************************************************************************/
/*-------------------------------------------------------------------------/
Version Record:
Update List:	V0.0 2020/12/28 (黄小岩)
1.初始模板版本创建.

Update List:	V0.1 2024/8/20 (黄小岩)
1.移植到当前项目.

**------------------------------------------------------------------------*/

/*include---------------------------------------------------*/
#include "drv_uart4.h"
#include "main.h"
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/


/*Global Variable-------------------------------------------*/
UART_HandleTypeDef UART4_InitStruct;

/*Function declare------------------------------------------*/
void User_UART4_Init(void);				// uart4.init
void user_UART4_MspInit(void);			// uart4.msp参数初始化

/*Function--------------------------------------------------*/
/*----------Start of program code----------*/

//==============================================================================//
/*
 *@Function		: void User_UART4_Init(void)
 *@Description	: uart4.初始化
 *Detailed		: uart4:[Txd4-,Rxd4-]
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//==============================================================================//
void User_UART4_Init(void)
{
    UART4_InitStruct.Instance = UART4;       // UART0/1/2/3/4
	
    UART4_InitStruct.Init.BaudRate = 115200;   // 2400/4800/9600/19200/38400/57600/115200
    UART4_InitStruct.Init.WordLength = UART_8DATAMOD;		// 8位.8/9字符长度
    UART4_InitStruct.Init.StopBits = UART_1STOPBIT;			// 1位.停止位
    UART4_InitStruct.Init.Parity = UART_PARITY_NONE;		// 无.奇偶检验
    UART4_InitStruct.Init.Mode = UART_MULTIDISABLE;			// 禁止.多处理器模式
    UART4_InitStruct.Init.DFilEn = UART_DFILDISABLE;		// 禁止.滤波使能
    UART4_InitStruct.Init.SleepEn = UART_SLEEPWAKE;			// 使能.睡眠唤醒
	
    if (HAL_UART_Init(&UART4_InitStruct) != HAL_OK)
    {
        Error_Handler();
    }
    
//    UART_Transmit_IT(&UART4_InitStruct);		// 使能.发送中断.TX
		CLEAR_BIT(UART4->CON2,UART_CON2_TXIEN);  //发送中断关闭
}
//==============================================================================//
/*
 *@Function		: void user_UART4_MspInit(void)
 *@Description	: uart4.msp参数初始化
 *Detailed		: uart4.其他参数初始化
 *@param in		: none
 *@param		: 统一在HAL_UART_MspInit()中调用
 *@return		: none
 */
//==============================================================================//
void user_UART4_MspInit(void)
{
	/* UART4.时钟使能*/
	  __HAL_RCC_UART4_CLK_ENABLE();  
	
    /*GPIO模块 UART4.复用功能设置*/
	  GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART4_SEL = UART4_IO_PA6_7;		// 映射口
//	GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART4_SEL = UART4_IO_PB6_7;		// 映射口
//	GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART4_SEL = UART4_IO_PB5_6;		// 映射口
//	GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART4_SEL = UART4_IO_PD8_9;		// 映射口
	
	  GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART_EC = UNEXCHANGE;			// 禁止.管脚互换 (EXCHANGE-使能,UNEXCHANGE-禁止)
	  GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART_EN = UART_4;				// 使能.UART4.模块
	
    HAL_GPIO_AF_Init(&GPIO_InitStruct);
    HAL_NVIC_SetPriority(UART4_IRQ, 0, 0);		//*中断优先级*//
    HAL_NVIC_EnableIRQ(UART4_IRQ);				//*中断使能*//
}

/*----------End of program code----------*/
