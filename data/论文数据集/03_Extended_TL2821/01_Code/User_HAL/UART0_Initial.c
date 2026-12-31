//*****************************************************************************************************************
//* @file uart_mcu.c 
//* @brief 单片机UART的一些配置和函数
//* @version V1.0
//* @author 
//* @date 20201113
//*****************************************************************************************************************
#include ".\CTK_Library\Config.h"
#include "User_HAL/User_HAL_H/00_User_HAL.h"

//*****************************************************************************************************************
//*@ Description:UART0_Init:UART0初始化
//* @param req - none
//* @param ind - none.
//* @return none
//*****************************************************************************************************************
void UART0_Init(void) 
{ 
	EA = 0;//关总中断；
	UART0_IP_SET;//设置UART0中断优级为高，根据实际应运设置优先级
	UART0_INT_FLAG_CLR;//清除UART0中断标志
	UART0_PORT_SET(UART0_PORT);//串口功能及映射选择0-为IO口功能,0选择PA0/1为串口，1选择PB3/4为串口，2/3选择PD4/5为串口
	
	#if(UART0_PORT == UART0_PA)
		TRISA &= ~0x02;//设置TXD0为输出
		TRISA |= 0x01;//设置RX0为输入
		PU_PA |= 0x01;//设置上拉
	#elif(UART0_PORT == UART0_PB)
		TRISB &= ~0x10;//设置TXD0为输出
		TRISB |= 0x08;//设置RX0为输入
		PU_PB |= 0x08;//设置上拉	
	#elif(UART0_PORT == UART0_PD)
		TRISD &= ~0x20;//设置TXD0为输出
		TRISD |= 0x10;//设置RX0为输入
		PU_PD |= 0x10;//设置上拉	
	
	#else

	#endif

	UART0_BDL = (uint8_t)M_HEX_OF_BR(UART0_CFG_BAUD_RATE);//设置波特率=BUSCLK/(16*(UART_BDH[0:1],UART_BDL))
	UART0_CON2 |= (((((uint16_t)(M_HEX_OF_BR(UART0_CFG_BAUD_RATE)))>>8)&0x03));//设置UART0_BDH[0:1]高两位
	
	UART0_TX_IE_SET(1);//UART0发送中断使能,1为中断使能，0为中断禁止
	UART0_RX_IE_SET(1);//UART0接收中断使能,1为中断使能，0为中断禁止
	UART0_MODULE_SET(1);//UAERT0模块开关,1为开，0为关
	
	UART0_MULTI_SET(0);//多处理器通信使能,1为使能，0为禁止
	UART0_RX_EN_SET(1);//接收使能 ,1为使能，0为禁止
	UART0_SEND_MODE_SET(0);//发送数据模式bit[3]：0：八位模式：1：9位模式模式

	
	TI0 = 0;//清除接收中断标志位
	RI0 = 0;//清除发送中断标志位
	
	UART0_IE_SET;//开UART中断使能				
	
	EA = 1;//开总中断
}

//***************************************************************************************************************** 
// 串口0中断服务子程序 
//***************************************************************************************************************** 
void UART0_ISR() interrupt 16
{    
//	unsigned char rx_data;	
	UART0_INT_FLAG_CLR;//清除UART0中断标志	

	if(RI0 == 1)
	{
		UART0_STATE = 0x17;//清除接收中断标志位
		Rx0_IR_Callback_fun();
	} 

	if(TI0 == 1)
	{
		UART0_STATE = 0x0F;//清除发送中断标志位
		Tx0_IR_Callback_fun();
	}   	
	
}















