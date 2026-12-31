/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2021
File name	: drv_uart0.c
Author	 	: 
Version	 	: V0.0
Created Date	：2022/2/16
Function 	: 串口UART0驱动的配置
Description	: none
***************************************************************************/

/*include---------------------------------------------------*/
#include "..\MCU_DRV\inc\drv_uart0.h"
#include "MCU_Init.h"
#include "..\USER_HALL\Inc\api_uart_protocol.h"
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/

/*Function declare------------------------------------------*/

/*Function--------------------------------------------------*/
/*----------Start of program code----------*/

//==============================================================================//
/*
*@Function	: UART0_Init
*@Description	: UART0初始化
*@param in	: none
*@param		: none
*@return	: none
*/
//==============================================================================//
void UART0_Init(void)
{
			EA = 0;//关总中断；
			UART0_IP_SET;//设置UART0中断优级为高，根据实际应运设置优先级
			UART0_INT_FLAG_CLR;//清除UART0中断标志
			UART0_PORT_SET(UART0_PORT);//UART_PC(RXD0C-TXD0C)映射为PC4/5为串口，UART_PE(RXD0A-TXD0A)射为PE4/5为串口，UART_PF(RXD0B-TXD0B)射为PF4/5为串口
			
			UART0_RX_EN_SET(0);//接收器使能 ,0为使能，1为禁止
			UART0_TX_EN_SET(0);//发送器使能 ,0为使能，1为禁止
			UART0_PC_SET(UART0_PORT_CHANGE);//TX/RX引脚功能互换,1为功能互换，0为功能不互换
		
		#if (UART0_PORT == UART0_PC)
			REG_ADDR = 0x19;REG_DATA |= 0x10;//PC4开启上拉
			REG_ADDR = 0x19;REG_DATA |= 0x20;//PC5开启上拉
		
			#if UART0_PORT_CHANGE
				REG_ADDR = 0x26;REG_DATA &= ~0x40;TRISC &= ~0x10;//PC4设置RXD0为输出
				REG_ADDR = 0x26;REG_DATA &= ~0x80;TRISC |=  0x20;//PC5设置TXD0为输入
			#else
				REG_ADDR = 0x26;REG_DATA &= ~0x40;TRISC |= 0x10;//PC4设置RXD0为输入
				REG_ADDR = 0x26;REG_DATA &= ~0x80;TRISC &= ~0x20;//PC5设置TXD0为输出
			#endif
		#elif(UART0_PORT == UART0_PE)

			REG_ADDR = 0x1B;REG_DATA |= 0x10;//PE4开启上拉
			REG_ADDR = 0x1B;REG_DATA |= 0x20;//PE5开启上拉
			
			#if UART0_PORT_CHANGE
				REG_ADDR = 0x27;REG_DATA &= ~0x01;TRISE &= ~0x10;//PE4设置RXD0为输出
				REG_ADDR = 0x27;REG_DATA &= ~0x02;TRISE |=  0x20;//PE5设置TXD0为输入
			#else
				REG_ADDR = 0x27;REG_DATA &= ~0x01;TRISE |= 0x10;//PE4设置RXD0为输入
				REG_ADDR = 0x27;REG_DATA &= ~0x02;TRISE &= ~0x20;//PE5设置TXD0为输出
			#endif
			
		#elif(UART0_PORT == UART0_PF)
			REG_ADDR = 0x1C;REG_DATA |= 0x10;//PF4开启上拉
			REG_ADDR = 0x1C;REG_DATA |= 0x20;//PF5开启上拉
			
			#if UART0_PORT_CHANGE
				EG_ADDR = 0x28;REG_DATA &= ~0x01; TRISF &= ~0x10;//PF4设置RXD0为输出
				REG_ADDR = 0x28;REG_DATA &= ~0x02;TRISF |=  0x20;//PF5设置TXD0为输入
			#else
				REG_ADDR = 0x28;REG_DATA &= ~0x01;TRISF |= 0x10;//PF4设置RXD0为输入
				REG_ADDR = 0x28;REG_DATA &= ~0x02;TRISF &= ~0x20;//PF5设置TXD0为输出
			#endif
		#else

		#endif
		
		#if (UART_BD_EXT_EN == 0)
			UART0_BDL = (uint8_t)M_HEX_OF_BR(UART0_CFG_BAUD_RATE);//设置波特率=BUSCLK/(16*(UART0_BDH[0:1],UART0_BDL))
			UART0_CON2 = ((((uint8_t)(M_HEX_OF_BR(UART0_CFG_BAUD_RATE)))>>8)&0x03);//设置UART0_BDH[0:1]高两位
		#elif (UART_BD_EXT_EN == 1)
			UART_BD_EXT_SET(1);//波特率配置扩展位选择:1:选择波特率模数扩展至12位,0:选择波特率模数不扩展
			UART0_BDL = (uchar)M_HEX_OF_BR(UART0_CFG_BAUD_RATE);//设置波特率=BUSCLK/(16*(UART0_BD_ADD[0:1],UART0_BDH[0:1],UART0_BDL))
			UART0_CON2 = ((((uint16_t)(M_HEX_OF_BR(UART0_CFG_BAUD_RATE)))>>8)&0x03);//设置UART0_BDH[0:1]位
			UART0_CON2 |= ((((uint16_t)(M_HEX_OF_BR(UART0_CFG_BAUD_RATE)))>>6)&0x30);//设置UART0_BD_ADD[0:1]位
		#else
		
		#endif
		
		UART0_CON2 &= (~UART0_TX_EN);//发送中断使能，0为禁止发送中断，1为允许发送中断
		UART0_CON2 |= (UART0_RX_EN);//接收中断使能，0为禁止接收中断，1为允许接收中断
		UART0_CON1 |= (UART0_MUDULE_EN);//使能UAERT0模块
		UART0_CON1 &= (~UART0_MULTI);//1:使能多处理器通信,0:不使能多处理器通信
		UART0_CON1 |= (UART0_RE_EN);//开启接收使能
		UART0_CON1 &= (~UART0_SEND_MODE); //发送数据模式bit[2]：0：八位模式：1：9位模式模式
		UART0_CON1 |= (UART0_STOP_BIT);//停止位;1:2位；0：1位
		UART0_CON1 &= (~UART0_ODD_EVEN_EN);//奇偶校验使能1：开启奇偶校验(开启奇偶校验时需开启9位数据模式)；0:关闭奇偶校验
		UART0_CON1 |= (UART0_ODD_EVEN_SE);//奇偶校验选择1：奇校验；0:偶校验
		UART0_STATE &= ((~UART0_RI)&(~UART0_TI));//清除接收中断标志位//清除发送中断标志位
		UART0_IE_SET;//开UART中断使能				
		EA = 1;//开总中断
}

	/**
	* @fn void UART0_ISR() interrupt 17
	* @brief 串口0中断服务子程序
	* @param 无
	* @retval 无
	*/
	void UART0_ISR() interrupt 17
	{    
			unsigned char temp = 0;	
			static uint8_t xdata addr_bak = 0;
			PUSH_REG_ADDR_SFR();
			UART0_INT_FLAG_CLR;//清除UART0中断标志  
			if ((UART0_STATE & UART0_RI))
			{
					UART0_STATE = 0x17;//清除接收中断标志位，发送8位模式
					temp = UART0_BUF;
					Rx_IR_Callback_fun(temp);				  					
			}
			if((UART0_STATE & 0x01))
			{
					UART0_STATE = 0x1E;//奇偶校验错误
			} 
			if((UART0_STATE & 0x02))
			{
					UART0_STATE = 0x1D;//帧错误
			}
			if((UART0_STATE & 0x04))
			{
					UART0_STATE = 0x1B;//接收溢出
			}
			if((UART0_STATE & 0x10))
			{
				UART0_STATE = 0x0F;//清除发送中断标志
				//在此添加发送数据
				Tx_IR_Callback_fun();				
			}
			POP_REG_ADDR_SFR();
	}






