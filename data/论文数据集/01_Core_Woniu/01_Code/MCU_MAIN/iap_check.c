#include "main.h"	
	#if (IAP_CHECK_EN == 1)
		uint8_t  rece_frame[10] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};	

		uint8_t  	send_frame[10] = {0xAA,0x55,0x02,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
		uint8_t  	iap_size = 0;
//		uint32_t  count = 0;
		uint8_t  	rece_count = 0;
		uint8_t 	rece_flag = 0;
		uint16_t  rece_frame_check_crc = 0;
		uint16_t  rece_frame_crc = 0;
		
		uint16_t  send_frame_crc = 0;
		uint8_t 	rece_frame_check_flag = 0;

		uint16_t  pack_line = 0;
//		uint8_t 	rece_data_head_flag = 0;
		uint8_t 	rece_data_flag = 0;

		uint32_t iap_addr = 0;
		p_iapFunction iap;
		
		uint32_t  systick_count = 0;
		uint32_t crc_result = 0;
	void UART_SendByte(UART_TypeDef *huart,uint8_t willsendbyte)
	{
		SET_BIT(huart->STATE_CLR,UART_STATE_CLR_TXEMFCL);
		huart->BUF = willsendbyte;
		while(READ_BIT(huart->STATE,UART_STATE_TXEMF) == 0);
		SET_BIT(huart->STATE_CLR,UART_STATE_CLR_TXEMFCL);
	}

	void UART_SendWord(UART_TypeDef *huart,uint16_t willsendword)
	{
		UART_SendByte(huart,willsendword >> 8);
		UART_SendByte(huart,(uint8_t)willsendword);
	}

	void UART_SendNByte(UART_TypeDef *huart,uint8_t n,uint8_t *nSendByte)  
	{
		uint8_t i = 0;
		for(i = 0; i < n; i++)
		{
			UART_SendByte(huart,*(nSendByte + i));
		}		
	}
	int fputc(int ch,FILE *f)
	{
		
		UART_SendByte(UART4,(uint8_t)ch);
		return ch;
	}
//-----------------------------------------------------------------//
//函数名称： uint16_t CRC16_Check(uint8_t *puchMsg, uint16_t usDataLe)
//函数功能： 计算CRC16
//输入参数： uint8_t *puchMsg：将要计算的数组：
//uint16_t usDataLe：将要计算的数组长度；
//返 回 值： uint16_t 返回CRC16
//-----------------------------------------------------------------//
uint16_t CRC16_Check(uint8_t *puchMsg, uint16_t usDataLen)
{
	unsigned short wCRCin = 0xFFFF;
	#if((CRC_MODE == 0) | (CRC_MODE == 1))
		
		unsigned short wCPoly = 0x8408;//[0x1021 _MSB;0x8408 _LSB;]//[0x8005 _MSB;0xA001 _LSB;]
		unsigned char wChar = 0;
		unsigned char i = 0;

	
	#if(CRC_MODE == 0)
		wCPoly = 0x8005;
	#endif
	
	#if(CRC_MODE == 1)
		wCPoly = 0x8408;
	#endif
	
	while (usDataLen--)
	{
		#if(CRC_MODE == 0)
/************MSB******************************/		
				wChar = *(puchMsg++);
				wCRCin ^= (wChar << 8);
				for(i = 0;i < 8;i++)
				{
					if(wCRCin & 0x8000)
						wCRCin = (wCRCin << 1) ^ wCPoly;
					else
						wCRCin = wCRCin << 1;
				}
/************MSB******************************/					
	#endif
	#if(CRC_MODE == 1)	
/************LSB******************************/				
				wChar = *(puchMsg++);
				wCRCin ^= (wChar);
				for(i = 0;i < 8;i++)
				{
					if(wCRCin & 0x0001)
						wCRCin = (wCRCin >> 1) ^ wCPoly;
					else
						wCRCin = wCRCin >> 1;
				}
/************LSB******************************/
	#endif
	
	
	}
	wCRCin ^= 0xFFFF;
	#endif
	
	#if(CRC_MODE == 2)	
		wCRCin = HAL_CRC_Calculate(&CRC_InitStruct,(uint32_t*)puchMsg,usDataLen);
	#endif
	
	return (wCRCin) ;
}

		/****************************************************************/
		//函数名：void Iap_Uart_Receive_Deal(void)
		//功  能：Iap UART 接收处理
		//参  数：
		//返回值：无
		/****************************************************************/
		void Iap_Uart_Receive_Deal(uint8_t temp)
		{
				
			if(rece_data_flag == 0)//指令帧
			{
				if(temp == 0xAA)
				{
						if(rece_flag == 0)
						{
							rece_flag = 1;
							rece_count = 0;
							rece_frame[rece_count] = temp;
						}
						else
						{
						
						}
				}
				if(rece_flag == 1)
				{
					rece_frame[rece_count] = temp;
					rece_count++;
					if(rece_count >= 10)
					{
						rece_count = 0;
						rece_flag = 0;
						rece_frame_crc = (((uint16_t)rece_frame[8]) << 8) | rece_frame[9];
						
						rece_frame_check_flag = 1;
						
					}
					else
					{
					
					}
				}
				else
				{
				
				}
			}
			else//数据帧
			{
				
			}
		}
		/****************************************************************/
		//函数名：void IAP_Check(void)
		//功  能：检测IAP升级命令
		//参  数：无
		//返回值：void
		/****************************************************************/			
		void IAP_Check(void)
		{
			if(rece_frame_check_flag == 1)//接收到一帧标记
			{
					rece_frame_check_crc = CRC16_Check(rece_frame,8);
					if(rece_frame_crc == rece_frame_check_crc)
					{
						if(rece_frame[3] == 0x01)//连接请求
						{
							
							if(rece_frame[4] == 0x02)//进入IAP空间
							{
								
								HAL_FLASH_NVRErase(4);//清除更新完成标记
								iap_addr = *(__IO uint32_t*) (IAP_LOADED_ADDR + 4);
								iap = (p_iapFunction) iap_addr;
								/* initialize user application's stack pointer */
								__set_MSP(*(__IO uint32_t*) IAP_LOADED_ADDR);
						
								/* jump to iap function */
								iap();
								
							}
							else if(rece_frame[4] == 0x03)
							{
									send_frame[3] = 0x01;
									send_frame[4] = 0xFC;
									send_frame[5] = 0xFF;
									send_frame[6] = 0xFF;
									send_frame[7] = 0xFF;
									send_frame[8] = 0x00;
									send_frame[9] = 0x00;
									send_frame_crc = CRC16_Check(send_frame,8);
									send_frame[8] = send_frame_crc >> 8;
									send_frame[9] = send_frame_crc;
									UART_SendNByte(IAP_UART_SEL,10,send_frame);//应答已进入APP工作模式
									rece_frame_crc = 0;
									rece_frame_check_crc = 0;
									rece_frame_check_flag = 0;
							}
						}
						else if(rece_frame[3] == 0x03)//主机校验请求
						{
							if(rece_frame[6] == 0x04)
							{
									send_frame[3] = 0x03;
									send_frame[4] = 0xCC;//从机响应校验信息高八位
									send_frame[5] = 0xCC;//从机响应校验信息低八位
									send_frame[6] = 0x04;
									send_frame[7] = 0xFF;
									send_frame[8] = 0x00;
									send_frame[9] = 0x00;
									send_frame_crc = CRC16_Check(send_frame,8);
									send_frame[8] = send_frame_crc >> 8;
									send_frame[9] = send_frame_crc;

									UART_SendNByte(IAP_UART_SEL,10,send_frame);//从机应答校验信息
									rece_frame_crc = 0;
									rece_frame_check_crc = 0;
									rece_frame_check_flag = 0;
							
							}
						}
						else if(rece_frame[3] == 0x04)//主机校验请求
						{
							if(rece_frame[6] == 0x80)
							{
								if(rece_frame[7] == 0x02)
								{	
									iap_addr = *(__IO uint32_t*) (IAP_LOADED_ADDR + 4);
									iap = (p_iapFunction) iap_addr;
									/* initialize user application's stack pointer */
									__set_MSP(*(__IO uint32_t*) IAP_LOADED_ADDR);

									/* jump to iap function */
									iap();
								}
//									send_frame[3] = 0x03;
//									send_frame[4] = 0xCC;//从机响应校验信息高八位
//									send_frame[5] = 0xCC;//从机响应校验信息低八位
//									send_frame[6] = 0x04;
//									send_frame[7] = 0xFF;
//									send_frame[8] = 0x00;
//									send_frame[9] = 0x00;
//									send_frame_crc = CRC16_Check(send_frame,8);
//									send_frame[8] = send_frame_crc >> 8;
//									send_frame[9] = send_frame_crc;
//									UART_SendNByte(IAP_UART_SEL,10,send_frame);//从机应答校验信息
//									rece_frame_crc = 0;
//									rece_frame_check_crc = 0;
//									rece_frame_check_flag = 0;
							}
						}
					}
					rece_frame_check_flag = 0;
			}
		}			
#endif
