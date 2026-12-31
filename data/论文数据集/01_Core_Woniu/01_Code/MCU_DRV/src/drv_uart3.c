/**************************************************************************
 * Copyright	: Chipsun CO.,Ltd 2024
 * File name	: drv_uart3.c
 * Author	 	: 
 * Version	 	: V0.2
 * Created Date	: 2024/10/8
 * Function 	: UART3.串口驱动的配置
 * Description	: BYD.uart3
***************************************************************************/
/*-------------------------------------------------------------------------/
Version Record:
Update List:	V0.0 2020/12/28 (黄小岩)
1.初始模板版本创建.

Update List:	V0.1 2024/8/20 (黄小岩)
1.移植到当前项目.

**------------------------------------------------------------------------*/

/*include---------------------------------------------------*/
#include "drv_uart3.h"
#include "main.h"
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/


/*Global Variable-------------------------------------------*/
UART_HandleTypeDef UART3_InitStruct;

/*Function declare------------------------------------------*/
void User_UART3_Init(void);				// uart3.init
void user_UART3_MspInit(void);			// uart3.msp参数初始化

/*Function--------------------------------------------------*/
/*----------Start of program code----------*/

//==============================================================================//
/*
 *@Function		: void User_UART3_Init(void)
 *@Description	: uart3.初始化
 *Detailed		: uart3:[Txd3-,Rxd3-]
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//==============================================================================//
void User_UART3_Init(void)
{
    UART3_InitStruct.Instance = UART3;       // UART0/1/2/3/4
	
    UART3_InitStruct.Init.BaudRate = 115200;   // 2400/4800/9600/19200/38400/57600/115200
    UART3_InitStruct.Init.WordLength = UART_8DATAMOD;		// 8位.8/9字符长度
    UART3_InitStruct.Init.StopBits = UART_1STOPBIT;			// 1位.停止位
    UART3_InitStruct.Init.Parity = UART_PARITY_NONE;		// 无.奇偶检验
    UART3_InitStruct.Init.Mode = UART_MULTIDISABLE;			// 禁止.多处理器模式
    UART3_InitStruct.Init.DFilEn = UART_DFILDISABLE;		// 禁止.滤波使能
    UART3_InitStruct.Init.SleepEn = UART_SLEEPWAKE;			// 使能.睡眠唤醒
	
    if (HAL_UART_Init(&UART3_InitStruct) != HAL_OK)
    {
        Error_Handler();
    }
    
//    UART_Transmit_IT(&UART4_InitStruct);		// 使能.发送中断.TX
		CLEAR_BIT(UART3->CON2,UART_CON2_TXIEN);  //发送中断关闭
}
//==============================================================================//
/*
 *@Function		: void user_UART3_MspInit(void)
 *@Description	: uart3.msp参数初始化
 *Detailed		: uart3.其他参数初始化
 *@param in		: none
 *@param		: 统一在HAL_UART_MspInit()中调用
 *@return		: none
 */
//==============================================================================//
void user_UART3_MspInit(void)
{
	/* UART3.时钟使能*/
	  __HAL_RCC_UART3_CLK_ENABLE();  
	
    /*GPIO模块 UART3.复用功能设置*/
	  GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART3_SEL = UART3_IO_PC5_6;		// 映射口
//	  GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART3_SEL = UART3_IO_PA0_1;		// 映射口
//	  GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART3_SEL = UART3_IO_PA14_15;		// 映射口	
	
	  GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART_EC = EXCHANGE;			// 禁止.管脚互换 (EXCHANGE-使能,UNEXCHANGE-禁止)
	  GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART_EN = UART_3;				// 使能.UART3.模块
	  GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.SW_IO_EN = SWD_DISABLE;     //SWD_ENABLE;
	
    HAL_GPIO_AF_Init(&GPIO_InitStruct);
    HAL_NVIC_SetPriority(UART3_IRQ, 0, 0);		//*中断优先级*//
    HAL_NVIC_EnableIRQ(UART3_IRQ);				//*中断使能*//
}

/*----------End of program code----------*/
