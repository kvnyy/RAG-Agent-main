/* Includes ------------------------------------------------------------------*/
#include "main.h"

#if TRACEMODE
	#if TRACEMODE_SEL
	
UART_HandleTypeDef UART_InitStruct;
uint8_t checksum = 0;


void UART_Trace_Init()
{
	UART_InitStruct.Instance = UART0;
	UART_InitStruct.Init.BaudRate = 230400;
	UART_InitStruct.Init.WordLength = UART_8DATAMOD;
	UART_InitStruct.Init.StopBits = UART_1STOPBIT;
	UART_InitStruct.Init.Parity = UART_PARITY_NONE;
	UART_InitStruct.Init.DFilEn = UART_DFILENABLE;
	UART_InitStruct.Init.SleepEn = UART_SLEEPWAKE;

	HAL_UART_Init(&UART_InitStruct);
	
	

}

void HAL_UART_MspInit(UART_HandleTypeDef *huart)
{
	
	__HAL_RCC_UART0_CLK_ENABLE();	
	
	GPIO_InitStruct.Instance = GPIO;
	
	GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART_EN = UART_0;
	GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.UARTx_IO_SEL_TypeDef.UART0_SEL = UART0_IO_PA12_13;
	
	HAL_GPIO_AF_Init(&GPIO_InitStruct);
	
}

void uart_tracemode_sendbytes(UART_HandleTypeDef *huart,uint8_t willsendbyte)
{
	SET_BIT(huart->Instance->STATE_CLR,UART_STATE_CLR_TXEMFCL);
	huart->Instance->BUF = willsendbyte;
	while(READ_BIT(huart->Instance->STATE,UART_STATE_TXEMF) == 0);
	SET_BIT(huart->Instance->STATE_CLR,UART_STATE_CLR_TXEMFCL);
}

void uart_tracemode_sendword(UART_HandleTypeDef *huart,uint16_t willsendword)
{
	uart_tracemode_sendbytes(huart,willsendword >> 8);
	checksum += willsendword >> 8;
	uart_tracemode_sendbytes(huart,(uint8_t)willsendword);
	checksum += (uint8_t)willsendword;	
}

void uart_tracemode()
{
	uint8_t num = 0;

	checksum = 0;
	#if SNS_NUM 
		base_line[SNS_NUM+2]=CFG_Rb; /* CH_MAX必须大于SNS_NUM+2，读取CFG_RB值以替换bf7807amxx_hal_cdc_conf.h文件中的CDC_RB_ADJ */
	#endif

	uart_tracemode_sendbytes(&UART_InitStruct,0xAA);							
	uart_tracemode_sendbytes(&UART_InitStruct,0xAE);							
	uart_tracemode_sendbytes(&UART_InitStruct,CH_MAX);					
	checksum = 0;
	for(num=0;num<CH_MAX;num++)
	{
		uart_tracemode_sendword(&UART_InitStruct,raw_data[num]);
		uart_tracemode_sendword(&UART_InitStruct,base_line[num]);		
		
	
	}
	
	uart_tracemode_sendbytes(&UART_InitStruct,keys_flag_Tracemode[0]);
	uart_tracemode_sendbytes(&UART_InitStruct,keys_flag_Tracemode[0]>>8);
	uart_tracemode_sendbytes(&UART_InitStruct,keys_flag_Tracemode[0]>>16);
	uart_tracemode_sendbytes(&UART_InitStruct,keys_flag_Tracemode[0]>>24);
	uart_tracemode_sendbytes(&UART_InitStruct,keys_flag_Tracemode[0]>>32);
	uart_tracemode_sendbytes(&UART_InitStruct,keys_flag_Tracemode[0]>>40);
	uart_tracemode_sendbytes(&UART_InitStruct,keys_flag_Tracemode[0]>>48);
	uart_tracemode_sendbytes(&UART_InitStruct,keys_flag_Tracemode[0]>>56);
	uart_tracemode_sendbytes(&UART_InitStruct,checksum); 
	uart_tracemode_sendbytes(&UART_InitStruct,0xAE);									
	uart_tracemode_sendbytes(&UART_InitStruct,0xAF);								
}
	
    #endif
#endif

