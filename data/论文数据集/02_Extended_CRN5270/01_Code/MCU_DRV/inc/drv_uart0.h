/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2021
File name	: drv_uart0.h
Author	 	: 
Version	 	: V0.0
Created Date	：2023/3/20
Function 	: 串口UART2驱动的配置
Description	: none
***************************************************************************/

/*Define to prevent recursive inclusion---------------------*/
#ifndef _DRV_UART0_H_
#define _DRV_UART0_H_

/*include---------------------------------------------------*/
#include <dataconfig.h>
#include <datatype.h>
/*----------------------------------------------------------*/


/*define----------------------------------------------------*/
#define UART0_PORT 						UART0_PE//选择UART0映射到UART0A_PE4/5(RXD,TXD),UART0B_PF4/5(RXD,TXD),UART0C_PC4/5(RXD,TXD)
#define UART0_CFG_BAUD_RATE   9600 // 波特率选择2400/4800/9600/14400/19200/38400/57600/115200,600时需要开启UART_BD_EXT_EN
#define UART0_PORT_CHANGE			0 //RX/TX引脚功能互换,1为功能互换，0为功能不互换

#define UART0_MUDULE_EN 	0x40//使能UAERT0模块
#define UART0_MULTI 			0x10//使能多处理器通信
#define UART0_RE_EN 			0x20//开启接收使能
#define UART0_STOP_BIT 		0x08//停止位;1:2位；0：1位
#define UART0_SEND_MODE 	0x04//发送数据模式bit[2]：0：八位模式：1：9位模式模式
#define UART0_ODD_EVEN_EN 0x02//奇偶校验使能1：开启奇偶校验；0:关闭奇偶校验
#define UART0_ODD_EVEN_SE 0x01//奇偶校验选择1：奇校验；0:偶校验

#define UART0_RX_EN 	0x04
#define UART0_TX_EN 	0x08
#define UART0_RI 			0x08
#define UART0_TI 			0x10
#define UART0_PE 			0x01
#define UART0_PF 			0x02
#define UART0_PC 			0x00

#define UART0_PORT_SET(x) {REG_ADDR = 0x34;REG_DATA &= ~(0x60);REG_DATA |= (0x60&(x<<5));}//串口功能映射选择0-为选择PC4/5为串口，1选择PE4/5为串口，2/3选择PF4/5为串口
#define UART0_ON_OFF(x) {UART0_CON1 &= ~(0x40);UART0_CON1 |= (0x40&(x<<6));}//UAERT模块开关,1为开，0为关
#define UART0_RX_EN_SET(x) 		 {UART_IO_CTRL1 &= ~(0x02);UART_IO_CTRL1 |= (0x02&(x<<1));}//接收使能 ,0为使能，1为禁止
#define UART0_TX_EN_SET(x) 		 {UART_IO_CTRL1 &= ~(0x01);UART_IO_CTRL1 |= (0x01&(x<<0));}//发送使能 ,0为使能，1为禁止
#define UART0_PC_SET(x) 	 		 {UART_IO_CTRL &= ~(0x01);UART_IO_CTRL |= (0x01&(x<<0));}//RX/TX引脚功能互换,1为功能互换，0为功能不互换

#define UART0_TX_IE_EN  (UART0_CON2 |= UART0_TX_EN)  //发送中断使能
#define UART0_TX_IE_DN  (UART0_CON2 &= ~(UART0_TX_EN)) //发送中断禁止

#define UART0_TX_FLAG_CLR (UART0_STATE = 0x0F)  //清除发送中断标志位

#define UART0_IE_SET IEN2 |= 0x04								//开UART中断使能
#define UART0_IE_CLR IEN2 &= ~0x04							//关UART中断使能
#define UART0_IP_SET IPL2 |= 0x04								//设置UART中断优先级为高
#define UART0_IP_CLR IPL2 &= ~0x04							//设置UART中断优先级为低
#define UART0_INT_FLAG_CLR IRCON2 &= ~0x04			// 清除UART中断标志位

/*----------------------------------------------------------*/
/*Function declare------------------------------------------*/
void UART0_Init(void);
/*----------------------------------------------------------*/



#endif

