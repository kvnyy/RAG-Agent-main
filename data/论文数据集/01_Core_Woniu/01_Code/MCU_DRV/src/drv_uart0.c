/**************************************************************************
 * Copyright	: Chipsun CO.,Ltd 2024
 * File name	: drv_uart0.c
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
#include "drv_uart0.h"
#include "main.h"
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/


/*Global Variable-------------------------------------------*/
UART_HandleTypeDef UART0_InitStruct;
GPIO_HandleTypeDef UART0_GPIO_InitStruct_pb13_pb12;
/*Function declare------------------------------------------*/
void User_UART0_Init(void);				// uart0.init
void user_UART0_MspInit(void);			// uart0.msp参数初始化
void User_UART0_SW_Reuse(void);   //SW口与串口0复用
/*Function--------------------------------------------------*/
/*----------Start of program code----------*/

//==============================================================================//
/*
 *@Function		: void User_UART0_Init(void)
 *@Description	: uart0.init
 *Detailed		: uart0:[Txd,Rxd]
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//==============================================================================//
void User_UART0_Init(void)
{
	  User_UART0_SW_Reuse();
	  
    UART0_InitStruct.Instance = UART0;       // UART0/1/2/3/4
	
    UART0_InitStruct.Init.BaudRate = 9600;   // 2400/4800/9600/19200/38400/57600/115200
    UART0_InitStruct.Init.WordLength = UART_8DATAMOD;		// 8位.8/9字符长度
    UART0_InitStruct.Init.StopBits = UART_1STOPBIT;			// 1位.停止位
    UART0_InitStruct.Init.Parity = UART_PARITY_NONE;		// 无.奇偶检验
    UART0_InitStruct.Init.Mode = UART_MULTIDISABLE;			// 禁止.多处理器模式
    UART0_InitStruct.Init.DFilEn = UART_DFILDISABLE;		// 禁止.滤波使能
    UART0_InitStruct.Init.SleepEn = UART_SLEEPWAKE;			// 使能.睡眠唤醒
	
    if (HAL_UART_Init(&UART0_InitStruct) != HAL_OK)
    {
        Error_Handler();
    }
    
//    UART_Transmit_IT(&UART2_InitStruct);		// 使能.发送中断.TX
		
		CLEAR_BIT(UART0->CON2,UART_CON2_TXIEN);
}
//==============================================================================//
/*
 *@Function		: void user_UART0_MspInit(void)
 *@Description	: uart0.msp参数初始化
 *Detailed		: uart0.其他参数初始化
 *@param in		: none
 *@param		: 统一在HAL_UART_MspInit()中调用
 *@return		: none
 */
//==============================================================================//
void user_UART0_MspInit(void)
{
	/* UART0.时钟使能*/
	__HAL_RCC_UART0_CLK_ENABLE();
	
    /*GPIO模块 UART0.复用功能设置*/
//	GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART0_SEL = UART0_IO_PA12_13;		// 映射口
	UART0_GPIO_InitStruct_pb13_pb12.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART0_SEL = UART0_IO_PB12_13;		// 映射口
    
	UART0_GPIO_InitStruct_pb13_pb12.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART_EC = UNEXCHANGE;			// 禁止.管脚互换 (EXCHANGE-使能,UNEXCHANGE-禁止)
	UART0_GPIO_InitStruct_pb13_pb12.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART_EN = UART_0;				// 使能.UART0.模块
	
	HAL_GPIO_AF_Init(&UART0_GPIO_InitStruct_pb13_pb12);
	HAL_NVIC_SetPriority(UART0_IRQ, 0, 0);		//*中断优先级*//
	HAL_NVIC_EnableIRQ(UART0_IRQ);				//*中断使能*//
}

//==============================================================================//
/*
 *@Function		: void User_UART0_SW_Reuse(void)
 *@Description	: uart0.msp参数初始化
 *Detailed		: uart0.IO口与SW口复用初始化
 *@param in		: none
 *@param		: 
 *@return		: none
 */
//==============================================================================//
void User_UART0_SW_Reuse(void)
{
	__HAL_RCC_GPIO_CLK_ENABLE();
	UART0_GPIO_InitStruct_pb13_pb12.Instance = GPIO;
	UART0_GPIO_InitStruct_pb13_pb12.GPIO_InitTypeDefStructure.GPIO_Pin = GPIO_PIN_12 | GPIO_PIN_13;
	UART0_GPIO_InitStruct_pb13_pb12.GPIO_InitTypeDefStructure.Odrain_en = DISABLE;
	UART0_GPIO_InitStruct_pb13_pb12.GPIO_InitTypeDefStructure.PU_Px = DISABLE;
	UART0_GPIO_InitStruct_pb13_pb12.GPIO_InitTypeDefStructure.State = Low_State;
	UART0_GPIO_InitStruct_pb13_pb12.GPIO_InitTypeDefStructure.Tris = Output;
	UART0_GPIO_InitStruct_pb13_pb12.GPIO_AFIO_TypeDefStructure.SW_IO_EN=SWD_DISABLE;
		
	HAL_GPIO_Init(&UART0_GPIO_InitStruct_pb13_pb12,GPIO_B);
  HAL_GPIO_AF_Init(&UART0_GPIO_InitStruct_pb13_pb12);	
}	

//==============================================================================//
/*
 *@Function		: void User_Swd_enable(void)
 *@Description	: 参数初始化
 *Detailed		: uart0.IO口与SW口复用初始化,开启SW映射
 *@param in		: none
 *@param		: 
 *@return		: none
 */
//==============================================================================//
void User_Swd_enable(void)
{
	__HAL_RCC_GPIO_CLK_ENABLE();
	UART0_GPIO_InitStruct_pb13_pb12.Instance = GPIO;
	UART0_GPIO_InitStruct_pb13_pb12.GPIO_InitTypeDefStructure.GPIO_Pin = GPIO_PIN_12 | GPIO_PIN_13;
	UART0_GPIO_InitStruct_pb13_pb12.GPIO_InitTypeDefStructure.Odrain_en = DISABLE;
	UART0_GPIO_InitStruct_pb13_pb12.GPIO_InitTypeDefStructure.PU_Px = DISABLE;
	UART0_GPIO_InitStruct_pb13_pb12.GPIO_InitTypeDefStructure.State = Low_State;
	UART0_GPIO_InitStruct_pb13_pb12.GPIO_InitTypeDefStructure.Tris = Output;
	UART0_GPIO_InitStruct_pb13_pb12.GPIO_AFIO_TypeDefStructure.SW_IO_EN=SWD_ENABLE;
		
	HAL_GPIO_Init(&UART0_GPIO_InitStruct_pb13_pb12,GPIO_B);
	HAL_GPIO_AF_Init(&UART0_GPIO_InitStruct_pb13_pb12);		
}

/*----------End of program code----------*/
