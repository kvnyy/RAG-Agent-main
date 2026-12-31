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
#include "..\MCU_DRV\inc\drv_uart1.h"
#include "..\USER_HALL\inc\api_faucet_protocol.h"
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
void UART1_Init(void)
{
			EA = 0;//关总中断；
			UART1_IP_SET;//设置UART1中断优级为高，根据实际应运设置优先级
			UART1_INT_FLAG_CLR;//清除UART1中断标志
			UART1_PORT_SET(UART1_PORT);//串口功能映射选择0-为选择PC6/7为串口，1选择PH4/5为串口
			
			UART1_RX_EN_SET(0);//接收器使能 ,0为使能，1为禁止
			UART1_TX_EN_SET(0);//发送器使能 ,0为使能，1为禁止
			UART1_PC_SET(UART1_PORT_CHANGE);//TX/RX引脚功能互换,1为功能互换，0为功能不互换
		
		#if (UART1_PORT == UART1_PH)

			REG_ADDR = 0x1E;REG_DATA |= 0x10;//PH4开启上拉
			REG_ADDR = 0x1E;REG_DATA |= 0x20;//PH5开启上拉
			#if UART1_PORT_CHANGE
				REG_ADDR = 0x29;REG_DATA &= ~0x10;TRISH &= ~0x10;//PH4设置RXD0为输出
				REG_ADDR = 0x29;REG_DATA &= ~0x20;TRISH |=  0x20;//PH5设置TXD0为输入
			#else
				REG_ADDR = 0x29;REG_DATA &= ~0x10;TRISH |= 0x10;//PH4设置RXD0为输入
				REG_ADDR = 0x29;REG_DATA &= ~0x20;TRISH &= ~0x20;//PH5设置TXD0为输出
		  #endif
		
		#elif(UART1_PORT == UART1_PC)

			REG_ADDR = 0x19;REG_DATA |= 0x40;//PC6开启上拉
			REG_ADDR = 0x19;REG_DATA |= 0x80;//PC7开启上拉
			#if UART1_PORT_CHANGE
				REG_ADDR = 0x52;REG_DATA &= ~0x04;TRISC &= ~0x40;//PC6设置RXD0为输出
				REG_ADDR = 0x52;REG_DATA &= ~0x08;TRISC |=  0x80;//PC7设置TXD0为输入
			#else
				REG_ADDR = 0x52;REG_DATA &= ~0x04;TRISC |= 0x40;//PC6设置RXD0为输入
				REG_ADDR = 0x52;REG_DATA &= ~0x08;TRISC &= ~0x80;//PC7设置TXD0为输出
			#endif
		#else

		#endif
		
		#if (UART_BD_EXT_EN == 0)
			UART1_BDL = (uint8_t)M_HEX_OF_BR(UART1_CFG_BAUD_RATE);//设置波特率=BUSCLK/(16*(UART1_BDH[0:1],UART1_BDL))
			UART1_CON2 = ((((uint16_t)(M_HEX_OF_BR(UART1_CFG_BAUD_RATE)))>>8)&0x03);//设置UART1_BDH[0:1]高两位
		#elif (UART_BD_EXT_EN == 1)
			UART_BD_EXT_SET(1);//波特率配置扩展位选择:1:选择波特率模数扩展至12位,0:选择波特率模数不扩展
			UART1_BDL = (uint8_t)M_HEX_OF_BR(UART1_CFG_BAUD_RATE);//设置波特率=BUSCLK/(16*(UART1_BD_ADD[0:1],UART1_BDH[0:1],UART1_BDL))
			UART1_CON2 = ((((uint16_t)(M_HEX_OF_BR(UART1_CFG_BAUD_RATE)))>>8)&0x03);//设置UART1_BDH[0:1]位
			UART1_CON2 |= ((((uint16_t)(M_HEX_OF_BR(UART1_CFG_BAUD_RATE)))>>6)&0x30);//设置UART1_BD_ADD[0:1]位
		#else
		
		#endif
	  
		UART1_CON2 &= (~UART1_TX_EN);//发送中断使能，0为禁止发送中断，1为允许发送中断
		UART1_CON2 |= (UART1_RX_EN);//接收中断使能，0为禁止接收中断，1为允许接收中断
		UART1_CON1 |= (UART1_MUDULE_EN);//使能UAERT0模块
		UART1_CON1 &= (~UART1_MULTI);//1:使能多处理器通信,0:不使能多处理器通信
		UART1_CON1 |= (UART1_RE_EN);//开启接收使能
		UART1_CON1 &=(~UART1_SEND_MODE); //发送数据模式bit[2]：0：八位模式：1：9位模式模式
		UART1_CON1 |= (UART1_STOP_BIT);//停止位;1:2位；0：1位
		UART1_CON1 &= (~UART1_ODD_EVEN_EN);//奇偶校验使能1：开启奇偶校验(开启奇偶校验时需开启9位数据模式)；0:关闭奇偶校验
		UART1_CON1 |= (UART1_ODD_EVEN_SE);//奇偶校验选择1：奇校验；0:偶校验
		UART1_STATE &= ((~UART1_RI)&(~UART1_TI));//清除接收中断标志位//清除发送中断标志位
		UART1_IE_SET;//开UART中断使能							
		EA = 1;//开总中断
}

/**
*@ Description:UART1_ISR:UART1中断函数
* @param req - none
* @param ind - none.
* @return none
*/
	void UART1_ISR() interrupt 18
	{    
			xdata unsigned char temp;	
			static uint8_t xdata addr_bak = 0;
			PUSH_REG_ADDR_SFR();
			UART1_INT_FLAG_CLR;//清除UART1中断标志	   
			if ((UART1_STATE & UART1_RI))
			{
					UART1_STATE = 0x17;//清除接收中断标志位，发送8位模式
					temp = UART1_BUF;	
				  Uart1_Rx_IR_Callback_fun(temp);
			} 
			if((UART1_STATE & 0x01))
			{
					UART1_STATE = 0x1E;//奇偶校验错误
			} 
			if((UART1_STATE & 0x02))
			{
					UART1_STATE = 0x1D;//帧错误
			}
			if((UART1_STATE & 0x04))
			{
					UART1_STATE = 0x1B;//接收溢出
			}
			
			if((UART1_STATE & 0x10))
			{
					UART1_STATE = 0x0F;//清除发送中断标志
					//在此添加发送数据
				Uart1_Tx_IR_Callback_fun();
			}
			POP_REG_ADDR_SFR();
	}






