/*************************************************
Copyright: chipsun 2020
File name: mainbord_uart_protocol.h
Author: 
Version: V00
Description:与主板通讯协议层

Others:
Log:20200611 初版
*************************************************/
#ifndef MAIN_UART_PROTOCOL_H
#define MAIN_UART_PROTOCOL_H

#ifdef __cplusplus
extern "C" {
#endif

/*include------------------------------------------------------------*/
#include "drv_uart0.h"

/*define-------------------------------------------------------------*/
/*串口发送配置*/
#define DISCOM_TX_DATABUF  (UART0->BUF)       //发送缓存寄存器
#define DISCOM_TX_ISR_EN   SET_BIT(UART0->CON2,UART_CON2_TXIEN)  //发送中断开启
#define DISCOM_TX_ISR_DN   CLEAR_BIT(UART0->CON2,UART_CON2_TXIEN)  //发送中断关闭
#define DISCOM_TX_IRFLAG_CLR() SET_BIT(UART0->STATE_CLR,UART_STATE_CLR_TXEMFCL) //清中断标志位

/*--------通讯参数----------------------*/
/*厂测步骤*/
enum
{
	C_FacTest_A0000 = 0x00,			    // 关
	C_FacTest_UA	= 0x01,			      // 显示驱动板版本
	C_FacTest_UB 	= 0x02,			      // 显示显示板版本
	C_FacTest_TDSOUT= 0x03,			    // 显示驱动板版本TDS 输出
	C_FacTest_TDSIN	= 0x04,			    // 显示驱动板版本TDS 输入

	C_FacTest_ValveIN  = 0x11,		  // 测试进水电磁阀
	C_FacTest_ValveOut = 0x12,		  // 测试出水电磁阀
	C_FacTest_ValveWa = 0x13,		    // 测试废水电磁阀
	C_FacTest_ValveD  = 0x14,		    // 测试D电磁阀
	C_FacTest_ValveE  = 0x15,		    // 测试E电磁阀
	C_FacTest_Motor   = 0x16,		    // 测试泵
};

/*厂测板的加速命令*/
enum
{
	C_Disp_A0000 = 0,			          // 关
 	C_Disp_AccT  = 0x11,		          // 加速 时间
  	C_Disp_AccF  = 0x22,		          // 加速 流量
	C_Disp_AccTF = 0x33,		          // 清除滤芯冲洗时间	
};

#define	c_TDSREF_Save		0xA5      //TDS校准值保存使能
/*通信标志位*/
typedef union{
	uint8_t faccm_flag;
	struct{
		uint8_t f_DispRxSucc : 1;
		uint8_t f_uartlost_f : 1;
		uint8_t f_T_Acc_CMD : 1;
		uint8_t f_F_Acc_CMD : 1;
		uint8_t f_reserve : 4;
	}bits;
}FACCOMM_FALG_T;

/*globle variable------------------------------------*/
extern uint8_t g_TdsRef_Save;   //TDS校准参数保存标志
extern uint8_t g_TestMode_Step; //厂测板的测试步骤
extern uint8_t g_FilterAcc_CMD; //加速指令
extern FACCOMM_FALG_T g_faccm_flag; //厂测协议的标志位
/*globle bit-----------------------------------------*/
//extern uint8_t g_uartlost_f;        //通讯失败
/*
*@description:返回串口的接收数据
*@param:rx_data
        串口接收到的数据
*@param:
*@return:none
};
*/
void Rx_IR_Callback_fun(uint8_t rx_data);

/*
*@description:发送中断调用的函数
*@param:none
*@param:
*@return:none
};
*/
void Tx_IR_Callback_fun(void);

/*主函数循环调用*/
void Uart_Serve_mainloop(void);

#ifdef __cplusplus
}
#endif

#endif

