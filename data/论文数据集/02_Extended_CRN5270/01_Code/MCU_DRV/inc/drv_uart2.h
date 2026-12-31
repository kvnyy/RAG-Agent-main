/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2021
File name	: drv_uart2.h
Author	 	: 
Version	 	: V0.0
Created Date	：2023/3/20
Function 	: 串口UART2驱动的配置
Description	: none
***************************************************************************/

/*Define to prevent recursive inclusion---------------------*/
#ifndef _DRV_UART2_H_
#define _DRV_UART2_H_

/*include---------------------------------------------------*/
#include <dataconfig.h>
#include <datatype.h>
/*----------------------------------------------------------*/


/*define----------------------------------------------------*/
#define UART2_CFG_BAUD_RATE   115200 // 波特率选择2400/4800/9600/14400/19200/38400/57600/115200,600时需要开启UART_BD_EXT_EN
#define UART2_PORT_CHANGE			0 //RX/TX引脚功能互换,1为功能互换，0为功能不互换

#define UART2_MUDULE_EN 	0x40//使能UAERT2模块
#define UART2_MULTI 			0x10//使能多处理器通信
#define UART2_RE_EN 			0x20//开启接收使能
#define UART2_STOP_BIT 		0x08//停止位;1:2位；0：1位
#define UART2_SEND_MODE 	0x04//发送数据模式bit[2]：0：八位模式：1：9位模式模式
#define UART2_ODD_EVEN_EN 0x02//奇偶校验使能1：开启奇偶校验；0:关闭奇偶校验
#define UART2_ODD_EVEN_SE 0x01//奇偶校验选择1：奇校验；0:偶校验

#define UART2_RX_EN 	0x04
#define UART2_TX_EN 	0x08
#define UART2_RI 			0x08
#define UART2_TI 			0x10

#define UART2_ON_OFF(x) 			 {UART2_CON1 &= ~(0x40);UART2_CON1 |= (0x40&(x<<6));}//UAERT模块开关,1为开，0为关
#define UART2_RX_EN_SET(x) 		 {UART_IO_CTRL1 &= ~(0x20);UART_IO_CTRL1 |= (0x20&(x<<5));}//接收使能 ,0为使能，1为禁止
#define UART2_TX_EN_SET(x) 		 {UART_IO_CTRL1 &= ~(0x10);UART_IO_CTRL1 |= (0x10&(x<<4));}//发送使能 ,0为使能，1为禁止
#define UART2_PC_SET(x) 	 		 {UART_IO_CTRL &= ~(0x04);UART_IO_CTRL |= (0x04&(x<<2));}//RX/TX引脚功能互换,1为功能互换，0为功能不互换

#define UART2_TX_IE_EN  (UART2_CON2 |= UART2_TX_EN)  //发送中断使能
#define UART2_TX_IE_DN  (UART2_CON2 &= ~(UART2_TX_EN)) //发送中断禁止

#define UART2_TX_FLAG_CLR (UART2_STATE = 0x0F)  //清除发送中断标志位

#define UART2_IE_SET IEN2 |= 0x01				      //开UART中断使能
#define UART2_IE_CLR IEN2 &= ~0x01						//关UART中断使能
#define UART2_IP_SET IPL2 |= 0x01						  //设置UART中断优先级为高
#define UART2_IP_CLR IPL2 &= ~0x01						//设置UART中断优先级为低
#define UART2_INT_FLAG_CLR (IRCON2 &= ~0x01)	 // 清除UART中断标志位

/*----------------------------------------------------------*/
/*Function declare------------------------------------------*/
void UART2_Init(void);
/*----------------------------------------------------------*/



#endif

