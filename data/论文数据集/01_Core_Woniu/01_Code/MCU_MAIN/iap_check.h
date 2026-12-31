#ifndef __IAP_CHECK_H__
#define __IAP_CHECK_H__

#ifdef __cplusplus
extern "C" {
#endif
#include "main.h"

#define IAP_CHECK_EN									1	// 1:使能编译，0:不使能编译

#define IAP_LOADED_ADDR                    0x00000000

#define IAP_UART_SEL UART4//IAP UART通信口选择

#define CRC_MODE 2//0:多项式为0x8005,MSB,初始值0xFFFF,异或值0xFFFF,1:多项式为0x1021,LSB,初始值0xFFFF,2:硬件CRC:多项式为0x1021,LSB

#if IAP_CHECK_EN

	typedef  void  (*p_iapFunction) (void);

	extern uint8_t  	send_frame[];
	extern uint8_t  	rece_frame[];
	extern uint8_t  	iap_size;
//	extern uint32_t  	count;
	extern uint8_t  	rece_count;
	extern uint8_t		rece_flag;
	extern uint16_t  	rece_frame_check_crc;
	extern uint16_t  	rece_frame_crc;
	extern uint16_t  	send_frame_crc;
	extern uint8_t  	rece_frame_check_flag;
	
	extern uint16_t  	pack_line;
//	extern uint8_t 		rece_data_head_flag;
	extern uint8_t 		rece_data_flag;
	
	extern uint32_t  systick_count;

	uint16_t CRC16_Check(uint8_t *puchMsg, uint16_t usDataLen);

	void IAP_Check(void);
	void Iap_Uart_Receive_Deal(uint8_t temp);
	
	void UART_SendByte(UART_TypeDef *huart,uint8_t willsendbyte);
	void UART_SendWord(UART_TypeDef *huart,uint16_t willsendword);
	void UART_SendNByte(UART_TypeDef *huart,uint8_t n,uint8_t *nSendByte);
#endif

#ifdef __cplusplus
}
#endif
	
#endif /* __GPIO_H */
