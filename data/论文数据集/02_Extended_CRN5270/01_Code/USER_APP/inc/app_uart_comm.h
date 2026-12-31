/*************************************************
Copyright: chipsun 2020
File name: mainbord_uart_protocol.h
Author: 
Version: V00
Description:与主板通讯协议层

Others:
Log:20200611 初版
*************************************************/
#ifndef APP_UART_COMM_H
#define APP_UART_COMM_H
/*include------------------------------------------------------------*/
#include "..\USER_HALL\inc\api_uart_protocol.h"

/*define-------------------------------------------------------------*/

/*--------通讯参数----------------------*/

/*globle variable----------------------------------------------------*/

/*extern function----------------------------------------------------*/
void Mainbord_comm_mainloop(void);
#endif

