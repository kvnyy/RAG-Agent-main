/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2021
File name	: drv_uart1.c
Author	 	: 
Version	 	: V0.0
Created Date	：2022/2/16
Function 	: 串口UART1驱动的配置
Description	: none
***************************************************************************/

/*include---------------------------------------------------*/
#include "..\MCU_DRV\inc\drv_uart2.h"
#include "..\USER_HALL\inc\jdjz_protocol.h"
#include "MCU_Init.h"
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/

/*Function declare------------------------------------------*/

/*Function--------------------------------------------------*/
/*----------Start of program code----------*/

//==============================================================================//
/*
*@Function	: UART1_Init
*@Description	: UART1初始化
*@param in	: none
*@param		: none
*@return	: none
*/
//==============================================================================//
void UART2_Init(void)
{
			EA = 0;//关总中断；
			UART2_IP_SET;//设置UART1中断优级为高，根据实际应运设置优先级
			UART2_INT_FLAG_CLR;//清除UART2中断标志
		
			UART2_RX_EN_SET(0);//接收器使能 ,0为使能，1为禁止
			UART2_TX_EN_SET(0);//发送器使能 ,0为使能，1为禁止
			UART2_PC_SET(UART2_PORT_CHANGE);//TX/RX引脚功能互换,1为功能互换，0为功能不互换
		
			#if UART2_PORT_CHANGE
				REG_ADDR = 0x51;REG_DATA &= ~0x20;TRISB |=0x02;//PB1设置为输入
				REG_ADDR = 0x51;REG_DATA &= ~0x10;TRISB &= ~0x01; //PB0设置为输出
			#else 
				REG_ADDR = 0x51;REG_DATA &= ~0x20;TRISB &= ~0x02;//PB1设置为输出
				REG_ADDR = 0x51;REG_DATA &= ~0x10;TRISB |= 0x01; //PB0设置为输入
			#endif
		
			#if (UART_BD_EXT_EN == 0)
				UART2_BDL = (uint8_t)M_HEX_OF_BR(UART2_CFG_BAUD_RATE);//设置波特率=BUSCLK/(16*(UART2_BDH[0:1],UART2_BDL))
				UART2_CON2 = ((((uint16_t)(M_HEX_OF_BR(UART2_CFG_BAUD_RATE)))>>8)&0x03);//设置UART2_BDH[0:1]高两位
			#elif (UART_BD_EXT_EN == 1)
				UART_BD_EXT_SET(1);//波特率配置扩展位选择:1:选择波特率模数扩展至12位,0:选择波特率模数不扩展
				UART2_BDL = (uint8_t)M_HEX_OF_BR(UART2_CFG_BAUD_RATE);//设置波特率=BUSCLK/(16*(UART2_BD_ADD[0:1],UART2_BDH[0:1],UART2_BDL))
				UART2_CON2 = ((((uint16_t)(M_HEX_OF_BR(UART2_CFG_BAUD_RATE)))>>8)&0x03);//设置UART2_BDH[0:1]位
				UART2_CON2 |= ((((uint16_t)(M_HEX_OF_BR(UART2_CFG_BAUD_RATE)))>>6)&0x30);//设置UART2_BD_ADD[0:1]位
			#else
			
			#endif
		
		
		UART2_CON2 &= ~(UART2_TX_EN);//发送中断使能，0为禁止发送中断，1为允许发送中断
		UART2_CON2 |=(UART2_RX_EN);//接收中断使能，0为禁止接收中断，1为允许接收中断
		UART2_CON1 |= (UART2_MUDULE_EN);//使能UAERT0模块
		UART2_CON1 &= (~UART2_MULTI);//1:使能多处理器通信,0:不使能多处理器通信
		UART2_CON1 |= (UART2_RE_EN);//开启接收使能
		UART2_CON1 &=(~UART2_SEND_MODE); //发送数据模式bit[2]：0：八位模式：1：9位模式模式
		UART2_CON1 |= (UART2_STOP_BIT);//停止位;1:2位；0：1位
		UART2_CON1 &= (~UART2_ODD_EVEN_EN);//奇偶校验使能1：开启奇偶校验(开启奇偶校验时需开启9位数据模式)；0:关闭奇偶校验
		UART2_CON1 |= (UART2_ODD_EVEN_SE);//奇偶校验选择1：奇校验；0:偶校验
		UART2_STATE &= ((~UART2_RI)&(~UART2_TI));//清除接收中断标志位//清除发送中断标志位

		UART2_IE_SET;//开UART2中断使能				
		EA = 1;//开总中断
}

	/**
	* @fn void UART2_ISR() interrupt 15
	* @brief 串口2中断服务子程序
	* @param 无
	* @retval 无
	*/
	void UART2_ISR() interrupt 15
	{    
			unsigned char temp;	
			static uint8_t xdata addr_bak = 0;
			PUSH_REG_ADDR_SFR();
			UART2_INT_FLAG_CLR;//清除UART2中断标志	   
			if ((UART2_STATE & UART2_RI))
			{
					UART2_STATE = 0x17;//清除接收中断标志位，发送8位模式
					temp = UART2_BUF;	
				  WIFI_RX_Isr_callback(temp);
			} 
			if((UART2_STATE & 0x01))
			{
					UART2_STATE = 0x1E;//奇偶校验错误
			} 
			if((UART2_STATE & 0x02))
			{
					UART2_STATE = 0x1D;//帧错误
			}
			if((UART2_STATE & 0x04))
			{
					UART2_STATE = 0x1B;//接收溢出
			}
			
			if((UART2_STATE & 0x10))
			{
					UART2_STATE = 0x0F;//清除发送中断标志
					//在此添加发送数据
				  WIFI_TX_Isr_callback();
			}
			POP_REG_ADDR_SFR();
	}






