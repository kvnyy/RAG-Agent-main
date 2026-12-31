/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2021
File name	: drv_uart1.h
Author	 	: 
Version	 	: V0.0
Created Date	：2022/2/16
Function 	: 串口UART1驱动的配置
Description	: none
***************************************************************************/

/*Define to prevent recursive inclusion---------------------*/
#ifndef _DRV_UART1_H_
#define _DRV_UART1_H_

/*include---------------------------------------------------*/
#include <dataconfig.h>
#include <datatype.h>
/*----------------------------------------------------------*/


/*define----------------------------------------------------*/
#define UART1_PORT 						UART1_PH//选择UART1映射到UART1A_PH4/5(RXD,TXD),UART1B_PC6/7(RXD,TXD)
#define UART1_CFG_BAUD_RATE   9600 // 波特率选择2400/4800/9600/14400/19200/38400/57600/115200,600时需要开启UART_BD_EXT_EN
#define UART1_PORT_CHANGE			0 //RX/TX引脚功能互换,1为功能互换，0为功能不互换

#define UART1_MUDULE_EN 	0x40//使能UAERT1模块
#define UART1_MULTI 			0x10//使能多处理器通信
#define UART1_RE_EN 			0x20//开启接收使能
#define UART1_STOP_BIT 		0x08//停止位;1:2位；0：1位
#define UART1_SEND_MODE 	0x04//发送数据模式bit[2]：0：八位模式：1：9位模式模式
#define UART1_ODD_EVEN_EN 0x02//奇偶校验使能1：开启奇偶校验；0:关闭奇偶校验
#define UART1_ODD_EVEN_SE 0x01//奇偶校验选择1：奇校验；0:偶校验

#define UART1_RX_EN 	0x04
#define UART1_TX_EN 	0x08
#define UART1_RI 			0x08
#define UART1_TI 			0x10
#define UART1_PH 			0x01
#define UART1_PC 			0x00

#define UART1_PORT_SET(x) {REG_ADDR = 0x34;REG_DATA &= ~(0x80);REG_DATA |= (0x80&(x<<7));}//串口功能映射选择0-为选择PC6/7为串口，1选择PH4/5为串口
#define UART1_ON_OFF(x) 	{UART1_CON1 &= ~(0x40);UART1_CON1 |= (0x40&(x<<6));}//UAERT模块开关,1为开，0为关
#define UART1_RX_EN_SET(x) 		 {UART_IO_CTRL1 &= ~(0x08);UART_IO_CTRL1 |= (0x08&(x<<3));}//接收使能 ,0为使能，1为禁止
#define UART1_TX_EN_SET(x) 		 {UART_IO_CTRL1 &= ~(0x04);UART_IO_CTRL1 |= (0x04&(x<<2));}//发送使能 ,0为使能，1为禁止
#define UART1_PC_SET(x) 	 		 {UART_IO_CTRL &= ~(0x02);UART_IO_CTRL |= (0x02&(x<<1));}//RX/TX引脚功能互换,1为功能互换，0为功能不互换

#define UART1_TX_IE_EN  (UART1_CON2 |= UART1_TX_EN)  //发送中断使能
#define UART1_TX_IE_DN  (UART1_CON2 &= (~UART1_TX_EN)) //发送中断禁止

#define UART1_IE_SET IEN2 |= 0x08													//开UART中断使能
#define UART1_IE_CLR IEN2 &= ~0x08												//关UART中断使能
#define UART1_IP_SET IPL2 |= 0x08													//设置UART中断优先级为高
#define UART1_IP_CLR IPL2 &= ~0x08												//设置UART中断优先级为低
#define UART1_INT_FLAG_CLR IRCON2 &= ~0x08								// 清除UART中断标志位

/*----------------------------------------------------------*/
/*Function declare------------------------------------------*/
void UART1_Init(void);
/*----------------------------------------------------------*/



#endif

