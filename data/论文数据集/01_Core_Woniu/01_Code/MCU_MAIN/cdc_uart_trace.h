/* Includes ------------------------------------------------------------------*/

#ifndef CDC_UART_TRACE_H
#define CDC_UART_TRACE_H

#include "main.h"

#if TRACEMODE
	#if TRACEMODE_SEL
		void UART_Trace_Init(void);
		void uart_trace_mode(void);
		void uart_tracemode_sendbytes(UART_HandleTypeDef *huart,uint8_t willsendbyte);
		void uart_tracemode_sendword(UART_HandleTypeDef *huart,uint16_t willsendword);
		void uart_tracemode(void);
		extern UART_HandleTypeDef UART_InitStruct;
		extern uint8_t checksum;
	#endif
#endif

#endif
