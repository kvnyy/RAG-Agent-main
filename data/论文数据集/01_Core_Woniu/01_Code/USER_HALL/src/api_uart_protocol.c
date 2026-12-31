/*************************************************
Copyright: chipsun 2020
File name: mainbord_uart_protocol.c
Author:
Version: V00
Description:与主板通讯协议层

Others:
Log:20200611 初版
*************************************************/
/*include--------------------------------------------------------------------*/
#include "api_uart_protocol.h"
#include "app_work_statues.h"
#include "app_error_deal.h"
#include "app_filter_deal.h"
#include "app_tds_cal.h"
#include "app_data_keep.h"
#include "api_adctds.h"
/*define---------------------------------------------------------------------*/
/*时基*/
#define UARTSCAN_TIMEBASE_MS (10) // 10MS时机

/*uart 参数*/
#define C_TXDATA_LENMAX (25)  // 发送数据的最长帧长
#define C_DISPTXCMD_LEN (9)	  // 发送命令的帧长
#define C_DISPTXDATA_LEN (15) // 发送数据的帧长
#define C_DISPRXCMD_LEN (14)  // 接收命令的帧长
#define c_FACTESTTXLEN (13)	  // 发送厂测数据的帧长

/**/
#define C_UARTBUILD (0XC0) // 连接指令
#define C_UARTWRITE (0XC0) // 逻辑主机写入指令
#define C_UARTGET (0X20)   // 从机提取主机数据指令

/*从机地址*/
enum
{
	C_SLAVE1_ADDR = 0X01, // 从机地址1，显示板
	C_SLAVE2_ADDR,		  // 从机地址2，龙头板
	C_EXTENT_ADDR,		  // 从机地址3，扩展地址
	C_SLAVE4_ADDR,		  // 从机地址4，预留
	C_SLAVE5_ADDR,		  // 从机地址5，厂测板
	C_SLAVE6_ADDR,		  // 从机地址6，虚拟从机
	C_HARDWARECHK_ADDR,	  // 硬件检测地址
	C_TESTASSIST_ADDR,	  // 厂测辅助工装地址
	c_WIFI_ADDR			  // WIFI接口地址
};

/*判断连接失败的时间*/
#define c_UartRxLost_Timer (2000 / UARTSCAN_TIMEBASE_MS) // 2S

/*Private Variable------------------------------*/
// static xdata TimeDly_t s_UartScan_TimeDly;    //uart处理的时机

static uint16_t s_UartRxLost_Timer = 0; // 判断通讯失联的时间
/*通讯数组*/

static uint8_t DispUartTxBuffer[C_TXDATA_LENMAX]; // Disp发送数组
static uint8_t DispUartRxBuffer[C_TXDATA_LENMAX]; // Disp接收数组
static uint8_t DispRxBufferTemp[C_TXDATA_LENMAX]; // Disp接收数组 缓存

static uint8_t s_DispTxTask_Intervaltime = 0; // 从机轮训的时间
static uint8_t s_DispUartTxBuffer_Len = 0;	  // 串口发送的数据帧长
static uint8_t s_DispUartRxBuffer_Len = 0;	  // 串口接收的数据帧长
static uint8_t s_DispTxDatalen_Count = 0;	  // 串口发送数据计数
static uint8_t s_DispRxDatalen_Count = 0;	  // 串口发送数据计数

static uint8_t RX_datalen_temp = 0; // 接收长度计数
/*test--------------------------------------*/
static uint8_t s_FacTest_TxDataAddr = 1; // 厂测数据轮询地址
/*globle variable---------------------------*/
uint8_t g_TdsRef_Save = 0;			  // TDS校准参数保存标志
uint8_t g_TestMode_Step = 0;		  // 厂测板的测试步骤
uint8_t g_FilterAcc_CMD = 0;		  // 加速指令
FACCOMM_FALG_T g_faccm_flag = {0x00}; // 厂测协议的标志位
/*标志位*/
// bit f_DispRxSucc = 0;                               //串口接收数据成功标志位
// bit f_uartlost_f = 0;                               //通讯失败
// bit f_T_Acc_CMD = 0;                                //时间加速
// bit f_F_Acc_CMD = 0;                                //流量寿命加速
/*Function Declare----------------------------*/
void UartScan_Slavefactory_fun(void); // 厂测板的地址,发送的字节数是13个字节
void UartTx_Enable(uint8_t de_TxLen, uint8_t de_RxLen);

/*
*@description:返回串口的接收数据
*@param:rx_data
		串口接收到的数据
*@param:
*@return:none
};
*/
void Rx_IR_Callback_fun(uint8_t rx_data)
{
	if (s_DispRxDatalen_Count < s_DispUartRxBuffer_Len)
	{
		DispRxBufferTemp[s_DispRxDatalen_Count++] = rx_data;
		if (s_DispRxDatalen_Count == s_DispUartRxBuffer_Len)
		{
			g_faccm_flag.bits.f_DispRxSucc = 1;
		}
	}
}

/*
*@description:发送中断调用的函数
*@param:none
*@param:
*@return:none
};
*/
void Tx_IR_Callback_fun(void)
{
	if (s_DispTxDatalen_Count < s_DispUartTxBuffer_Len)
	{
		DISCOM_TX_DATABUF = DispUartTxBuffer[s_DispTxDatalen_Count++];
		if (s_DispTxDatalen_Count == s_DispUartTxBuffer_Len)
		{
			DISCOM_TX_ISR_DN; // 关发送中断
		}
	}
}

/*
*@description:控制板链接从机的通讯 任务扫描
*@            10ms进入1次，没80ms切换一个从机
*@param:none
*@param:
*@return:none
};
*/
void Uart_Serve_mainloop(void)
{
	uint8_t d_checktempA, d_checktempB;
	//	uint8_t d_GetDataCmd = 0;
	//	uint16_t d_AD_temp = 0;
	uint16_t d_tds_chk_temp = 0;
	//	if (TimeDly_ms(&s_UartScan_TimeDly,UARTSCAN_TIMEBASE_MS) == 1){
	/*判断通讯失败的时间计时*/
	s_UartRxLost_Timer++;
	if (s_UartRxLost_Timer >= c_UartRxLost_Timer)
	{
		s_UartRxLost_Timer = c_UartRxLost_Timer;
		g_faccm_flag.bits.f_uartlost_f = 1;
	}
	else
	{
		g_faccm_flag.bits.f_uartlost_f = 0;
	}

	if (s_DispTxTask_Intervaltime == (8))
	{
		/*扩展地址*/
		UartScan_Slavefactory_fun();
	}
	else if (s_DispTxTask_Intervaltime > (8))
	{
		s_DispTxTask_Intervaltime = 0;
	}
	s_DispTxTask_Intervaltime++;

	/*接收数据处理---------------------------*/
	if (g_faccm_flag.bits.f_DispRxSucc)
	{
		/*搬运数据*/
		for (RX_datalen_temp = 0; RX_datalen_temp < s_DispUartRxBuffer_Len; RX_datalen_temp++)
		{
			DispUartRxBuffer[RX_datalen_temp] = DispRxBufferTemp[RX_datalen_temp];
		}
		RX_datalen_temp = 0;

		g_faccm_flag.bits.f_DispRxSucc = 0;

		d_checktempA = DispUartRxBuffer[4] + DispUartRxBuffer[5] + DispUartRxBuffer[6] + DispUartRxBuffer[7] + DispUartRxBuffer[8] + DispUartRxBuffer[9] + DispUartRxBuffer[10] + DispUartRxBuffer[11];
		d_checktempB = 0xAA + 0x55 + d_checktempA + DispUartRxBuffer[2] + DispUartRxBuffer[3]; // 校验和

		if ((DispUartRxBuffer[0] == 0xAA) && (DispUartRxBuffer[1] == 0x55))
		{
			if ((DispUartRxBuffer[12] == d_checktempA) && (DispUartRxBuffer[13] == d_checktempB))
			{
				if ((DispUartRxBuffer[3] & 0xe0) == C_UARTGET)
				{
					/*去从机地址*/
					DispUartRxBuffer[3] &= 0x1f;

					if (DispUartRxBuffer[3] == C_SLAVE5_ADDR)
					{
						/*厂测板地址*/
						s_UartRxLost_Timer = 0;
						g_TestMode_Step = DispUartRxBuffer[4];
						g_TdsRef_Save = DispUartRxBuffer[10]; // 保存TDS校准值
						d_tds_chk_temp = DispUartRxBuffer[5];
						d_tds_chk_temp <<= 8;
						d_tds_chk_temp += DispUartRxBuffer[6];
						Write_TDS_CheckValue(0, d_tds_chk_temp);
						if (g_TestMode_Step == C_FacTest_TDSIN)
							if (DispUartRxBuffer[10] == c_TDSREF_Save)
							{
								g_TDSIn_Ref_EE = d_tds_chk_temp;
							}

						d_tds_chk_temp = DispUartRxBuffer[7];
						d_tds_chk_temp <<= 8;
						d_tds_chk_temp += DispUartRxBuffer[8];
						Write_TDS_CheckValue(1, d_tds_chk_temp);
						if (g_TestMode_Step == C_FacTest_TDSOUT)
						{
							if (DispUartRxBuffer[10] == c_TDSREF_Save)
							{
								g_TDSOut_Ref_EE = d_tds_chk_temp;
							}
						}
						g_FilterAcc_CMD = DispUartRxBuffer[9];
						/*时间加速*/
						if ((g_FilterAcc_CMD & C_Disp_AccT) == C_Disp_AccT)
						{ // 时间加速
							if (!g_faccm_flag.bits.f_T_Acc_CMD)
							{
								g_F1.sec = 0;
								g_F2.sec = 0;
								g_faccm_flag.bits.f_T_Acc_CMD = 1;
							}
						}
						else
						{
							g_faccm_flag.bits.f_T_Acc_CMD = 0;
						}
						/*流量加速*/
						if ((g_FilterAcc_CMD & C_Disp_AccF) == C_Disp_AccF)
						{ // 流量加速
							if (!g_faccm_flag.bits.f_F_Acc_CMD)
							{
								g_F1.Liter = 0;
								g_F2.Liter = 0;
								g_faccm_flag.bits.f_F_Acc_CMD = 1;
							}
						}
						else
						{
							g_faccm_flag.bits.f_F_Acc_CMD = 0;
						}
					}
				}
			}
		}
	}
	//	}
}

/*
*@description:每60ms轮训一个从机地址,厂测从机的地址,发送字节13个
*@param:none
*@param:
*@return:none
};
*/
void UartScan_Slavefactory_fun(void)
{
	uint16_t ad_temp = 0;
	DispUartTxBuffer[0] = 0xAA;
	DispUartTxBuffer[1] = 0x55;
	DispUartTxBuffer[2] = c_FACTESTTXLEN;			   // 帧长,这边的帧长不能改,要改的话要改厂测板
	DispUartTxBuffer[3] = C_SLAVE5_ADDR | C_UARTBUILD; // 发送从机地址
	DispUartTxBuffer[4] = s_FacTest_TxDataAddr;
	if (s_FacTest_TxDataAddr == 1)
	{
		DispUartTxBuffer[5] = 0;
		DispUartTxBuffer[6] = C_PRODUC_SPEC;
		DispUartTxBuffer[7] = C_SOFTWAREVERSION;
		DispUartTxBuffer[8] = 0X00;
		DispUartTxBuffer[9] = 0X00;
		DispUartTxBuffer[10] = (uint8_t)(g_F1.flow >> 8); // 滤芯1流量高字节
		DispUartTxBuffer[11] = (uint8_t)(g_F1.flow);	  // 滤芯1流量低字节
		s_FacTest_TxDataAddr = 2;
	}
	else if (s_FacTest_TxDataAddr == 2)
	{
		DispUartTxBuffer[5] = (uint8_t)(TDSIN_Param.TDS_Value >> 8);
		DispUartTxBuffer[6] = (uint8_t)(TDSIN_Param.TDS_Value);
		DispUartTxBuffer[7] = (uint8_t)(TDSOUT_Param.TDS_Value >> 8);
		DispUartTxBuffer[8] = (uint8_t)(TDSOUT_Param.TDS_Value);
		DispUartTxBuffer[9] = (uint8_t)(g_TDSOut_Ref_EE >> 8);
		DispUartTxBuffer[10] = (uint8_t)(g_TDSOut_Ref_EE);
		DispUartTxBuffer[11] = g_Error_Flag;
		s_FacTest_TxDataAddr = 3;
	}
	else if (s_FacTest_TxDataAddr == 3)
	{
		DispUartTxBuffer[5] = 0x00;
		DispUartTxBuffer[6] = (uint8_t)(TDSOUT_Param.Temperature);
		DispUartTxBuffer[7] = (uint8_t)(g_F1.time_h >> 8); // 滤芯1时间高字节
		DispUartTxBuffer[8] = (uint8_t)(g_F1.time_h);	   // 滤芯1时间低字节
		DispUartTxBuffer[9] = (uint8_t)(g_F1.flow >> 8);   // 滤芯1流量高字节
		DispUartTxBuffer[10] = (uint8_t)(g_F1.flow);	   // 滤芯1流量低字节
		DispUartTxBuffer[11] = 0x00;
		s_FacTest_TxDataAddr = 4;
	}
	else if (s_FacTest_TxDataAddr == 4)
	{
		ad_temp = Get_WaterLeak_12bitAD();
		DispUartTxBuffer[5] = g_State_Work;
		DispUartTxBuffer[6] = g_Cmd_Work;
		DispUartTxBuffer[7] = (uint8_t)(ad_temp >> 8);
		DispUartTxBuffer[8] = (uint8_t)(ad_temp);
		DispUartTxBuffer[9] = 0x00;
		DispUartTxBuffer[10] = 0x00;
		DispUartTxBuffer[11] = 0x00;
		s_FacTest_TxDataAddr = 5;
	}
	else if (s_FacTest_TxDataAddr == 5)
	{
		DispUartTxBuffer[5] = (uint8_t)(g_TDSIn_Ref_EE >> 8);
		DispUartTxBuffer[6] = (uint8_t)(g_TDSIn_Ref_EE);
		DispUartTxBuffer[7] = (uint8_t)(TDSOUT_Param.Temperature);
		DispUartTxBuffer[8] = (uint8_t)(TDSOUT_Param.Temperature);
		DispUartTxBuffer[9] = 0x00;
		DispUartTxBuffer[10] = 0x00;
		DispUartTxBuffer[11] = 0;
		s_FacTest_TxDataAddr = 1;
	}
	DispUartTxBuffer[12] = DispUartTxBuffer[0] + DispUartTxBuffer[1] + DispUartTxBuffer[2] + DispUartTxBuffer[3] +
						   DispUartTxBuffer[4] + DispUartTxBuffer[5] + DispUartTxBuffer[6] + DispUartTxBuffer[7] +
						   DispUartTxBuffer[8] + DispUartTxBuffer[9] + DispUartTxBuffer[10] + DispUartTxBuffer[11]; // 所有数据的校验和
	UartTx_Enable(c_FACTESTTXLEN, C_DISPRXCMD_LEN);
}

/*
*@description:发送使能
*@param:none
*@param:
*@return:none
};
*/
void UartTx_Enable(uint8_t de_TxLen, uint8_t de_RxLen)
{
	s_DispUartTxBuffer_Len = de_TxLen;
	s_DispUartRxBuffer_Len = de_RxLen;
	DISCOM_TX_IRFLAG_CLR();
	DISCOM_TX_DATABUF = DispUartTxBuffer[0];
	s_DispTxDatalen_Count = 1;
	s_DispRxDatalen_Count = 0;
	DISCOM_TX_ISR_EN;
}
