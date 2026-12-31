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
 #include "MCU_Init.h"
 #include "..\USER_HALL\inc\api_uart_protocol.h"
 #include "..\USER_HALL\inc\api_adctds.h"
 #include "..\USER_APP\inc\app_work_statues.h"
 #include "..\USER_APP\inc\app_error_deal.h"
 #include "..\USER_APP\inc\app_filter_deal.h"
 #include "..\USER_APP\inc\app_key_deal.h"
 #include "..\USER_APP\inc\app_buzz_deal.h"
 #include "..\USER_APP\inc\app_data_keep.h"
 #include "..\USER_APP\Inc\app_tds_cal.h"
 #include "..\USER_HALL\inc\api_hlpress_sw.h"
 #include "..\USER_APP\inc\app_factory_test.h"
/*define---------------------------------------------------------------------*/
/*时基*/
#define UARTSCAN_TIMEBASE_MS  (10)    //10MS时机

/*uart 参数*/
#define C_TXDATA_LENMAX       (25)   //发送数据的最长帧长
#define C_DISPTXCMD_LEN       (9)    //发送命令的帧长
#define C_DISPTXDATA_LEN      (15)   //发送数据的帧长 
#define C_DISPRXCMD_LEN       (14)   //接收命令的帧长
#define c_FACTESTTXLEN			  (13)	 //发送厂测数据的帧长

/**/
#define C_UARTBUILD           (0XC0) //连接指令
#define C_UARTWRITE           (0XC0) //逻辑主机写入指令
#define C_UARTGET             (0X20) //从机提取主机数据指令


/*从机地址*/
enum{
	C_SLAVE1_ADDR = 0X01,             //从机地址1，显示板
	C_SLAVE2_ADDR,                    //从机地址2，龙头板
	C_EXTENT_ADDR,                    //从机地址3，扩展地址
	C_SLAVE4_ADDR,                    //从机地址4，预留
	C_SLAVE5_ADDR,                    //从机地址5，厂测板
	C_SLAVE6_ADDR,                    //从机地址6，虚拟从机
	C_HARDWARECHK_ADDR,               //硬件检测地址
	C_TESTASSIST_ADDR,                //厂测辅助工装地址
	c_WIFI_ADDR                       //WIFI接口地址
};
/*命令字*/
enum{
	c_UartCmd1_addr  = 0x01,				  // 控制命令 0x01
	c_UartCmd2_addr  = 0x02,				  // 控制命令 0x02
	c_UartCmd3_addr  = 0x03,				  // 
	c_UartCmd4_addr  = 0x04,				  // 
	c_UartCmd5_addr  = 0x05,				  // 
	c_UartCmd6_addr  = 0x06,				  //
	c_UartCmd7_addr  = 0x07,				  //
	c_UartCmd8_addr  = 0x08,				  // 
	c_UartCmd9_addr  = 0x09,				  // 
	c_UartCmd10_addr = 0x0A,				  // 
	c_UartCmd11_addr = 0x0B,				  // 
	c_UartCmd12_addr = 0x0C,				  //
	c_UartCmd13_addr = 0x0D,				  //
	c_UartCmd14_addr = 0x0E,				  // 
	c_UartCmd15_addr = 0x0F,				  // 
	c_UartCmd16_addr = 0x10,				  // 	
};

code uint8_t C_RadioBuff_0x0E[8] = 
{// 写入Uart主机缓存→ 流量寿命设置值
	0x11,0x22,
	(C_F3TOTALLIFE_L%256),(C_F3TOTALLIFE_L/256),	
	(C_F2TOTALLIFE_L%256),(C_F2TOTALLIFE_L/256),	
	(C_F1TOTALLIFE_L%256),(C_F1TOTALLIFE_L/256),	
};

code uint8_t  C_RadioBuff_0x0F[8]=
{// U写入Uart主机缓存→ 时间寿命设置值
	0x33,0x44,
	(C_F3TOTALLIFE_HOUR%256),(C_F3TOTALLIFE_HOUR/256),	
	(C_F2TOTALLIFE_HOUR%256),(C_F2TOTALLIFE_HOUR/256),	
	(C_F1TOTALLIFE_HOUR%256),(C_F1TOTALLIFE_HOUR/256),	
};

code uint8_t  C_RadioBuff_0x10[8]=
{// 写入Uart主机缓存→ UV灯 + 机器功能选择位
	C_SOFTWAREVERSION,0x66,
	0x00,0x00,
	0x00,0x00,
	0x00,0x00,	
};

/*判断连接失败的时间*/
#define	c_UartRxLost_Timer		(2000/UARTSCAN_TIMEBASE_MS) //2S

/*Private Variable------------------------------*/
//static xdata TimeDly_t s_UartScan_TimeDly;    //uart处理的时机

static xdata uint16_t s_UartRxLost_Timer = 0; //判断通讯失联的时间
/*通讯数组*/

static xdata uint8_t DispUartTxBuffer[C_TXDATA_LENMAX];	  // Disp发送数组
static xdata uint8_t DispUartRxBuffer[C_TXDATA_LENMAX];		// Disp接收数组
static xdata uint8_t DispRxBufferTemp[C_TXDATA_LENMAX];		// Disp接收数组 缓存 

static xdata uint8_t s_DispTxTask_Intervaltime = 0;       //从机轮训的时间
static xdata uint8_t s_DispUartTxBuffer_Len = 0;					// 串口发送的数据帧长
static xdata uint8_t s_DispUartRxBuffer_Len = 0;					// 串口接收的数据帧长
static xdata uint8_t s_DispTxDatalen_Count = 0;           //串口发送数据计数
static xdata uint8_t s_DispRxDatalen_Count = 0;           //串口发送数据计数

static xdata uint8_t RX_datalen_temp = 0;                 //接收长度计数

static xdata uint16_t s_TapTds_Temp = 0;           //TDS显示缓存，用于处于超过999的时候十位四舍五入显示
/*test--------------------------------------*/
static xdata uint8_t s_FacTest_TxDataAddr = 1;						// 厂测数据轮询地址
/*globle variable---------------------------*/
xdata uint8_t g_TestMode_Step = 0;     //厂测板的测试步骤
xdata uint8_t g_FilterAcc_CMD = 0;     //加速指令
xdata uint8_t g_TdsRef_Save = 0;       //TDS校准参数保存标志
xdata uint8_t g_Tap_SW = 0;            //龙头的开关状态
/*标志位*/
bit f_DispRxSucc = 0;                                     //串口接收数据成功标志位
bit f_uartlost_f = 0;                                     //通讯失败
bit f_T_Acc_CMD = 0;                                      //时间加速
bit f_F_Acc_CMD = 0;                                      //流量寿命加速
/*Function Declare----------------------------*/
void UartScan_Slave_fun(uint8_t Slave_addr);              //轮询从机函数
void UartScan_Slavefactory_fun(void);                     //厂测板的地址,发送的字节数是13个字节
void PutWordTo_DispTxBuff(uint16_t d_TxDataW3,uint16_t d_TxDataW2,uint16_t d_TxDataW1,uint16_t d_TxDataW0);
/*发送数据使能*/
#define UartTx_Enable(de_TxLen,de_RxLen)   \
				s_DispUartTxBuffer_Len = de_TxLen; \
				s_DispUartRxBuffer_Len = de_RxLen; \ 
				DISCOM_TX_IRFLAG_CLR;              \
				DISCOM_TX_DATABUF = DispUartTxBuffer[0]; \
        s_DispTxDatalen_Count = 1;         \
				s_DispRxDatalen_Count = 0;         \
				DISCOM_TX_ISR_EN;  //开发送中断 
  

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
	if (s_DispRxDatalen_Count < s_DispUartRxBuffer_Len){
		DispRxBufferTemp[s_DispRxDatalen_Count++] = rx_data;
		if (s_DispRxDatalen_Count == s_DispUartRxBuffer_Len){
			f_DispRxSucc = 1;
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
	if (s_DispTxDatalen_Count < s_DispUartTxBuffer_Len){
		DISCOM_TX_DATABUF = DispUartTxBuffer[s_DispTxDatalen_Count++];
		if (s_DispTxDatalen_Count == s_DispUartTxBuffer_Len){
			DISCOM_TX_ISR_DN;     //关发送中断
		}
	}
}


/*
*@description:控制板链接从机的通讯 任务扫描
*@            6ms进入1次，没60ms切换一个从机
*@param:none
*@param:
*@return:none
};
*/
void Uart_Serve_mainloop(void)
{
	xdata uint8_t d_checktempA,d_checktempB;
	xdata uint8_t d_GetDataCmd = 0;
	xdata uint16_t d_AD_temp = 0;
	xdata uint16_t d_tds_chk_temp = 0;
//	if (TimeDly_ms(&s_UartScan_TimeDly,UARTSCAN_TIMEBASE_MS) == 1){
		/*判断通讯失败的时间计时*/
		s_UartRxLost_Timer++;
		if (s_UartRxLost_Timer >= c_UartRxLost_Timer){
			s_UartRxLost_Timer = c_UartRxLost_Timer;
			f_uartlost_f = 1;
		}
		else{
			f_uartlost_f = 0;
		}
		
//    if(s_DispTxTask_Intervaltime == (8))
//		{
//			UartScan_Slave_fun(C_SLAVE2_ADDR);
//		}
//		else 
		if(s_DispTxTask_Intervaltime == (16)){
			/*扩展地址*/
			UartScan_Slavefactory_fun();
		}
		else if (s_DispTxTask_Intervaltime > (16)){
			s_DispTxTask_Intervaltime = 0;
		}
		s_DispTxTask_Intervaltime++;
	
		/*接收数据处理---------------------------*/
		if (f_DispRxSucc){
      /*搬运数据*/			
			for (RX_datalen_temp = 0;RX_datalen_temp < s_DispUartRxBuffer_Len;RX_datalen_temp++){
					DispUartRxBuffer[RX_datalen_temp] = DispRxBufferTemp[RX_datalen_temp];
			}
			RX_datalen_temp = 0;
			
			f_DispRxSucc = 0;			
			d_checktempA = DispUartRxBuffer[4] + DispUartRxBuffer[5] + DispUartRxBuffer[6]  + DispUartRxBuffer[7] \
			+ DispUartRxBuffer[8] + DispUartRxBuffer[9] + DispUartRxBuffer[10] + DispUartRxBuffer[11];
			d_checktempB = 0xAA+0x55 + d_checktempA    + DispUartRxBuffer[2] + DispUartRxBuffer[3];	// 校验和	
			
			if((DispUartRxBuffer[0]	== 0xAA) && (DispUartRxBuffer[1]	== 0x55)){
				if ((DispUartRxBuffer[12]	== d_checktempA) && (DispUartRxBuffer[13]	== d_checktempB)){
					if ((DispUartRxBuffer[3] & 0xe0) == C_UARTGET){
						/*去从机地址*/
						DispUartRxBuffer[3] &= 0x1f;
						
						if (DispUartRxBuffer[3] == C_SLAVE5_ADDR){
							/*厂测板地址*/
							g_TdsRef_Save = DispUartRxBuffer[10];				// 保存TDS校准值
							g_TestMode_Step = DispUartRxBuffer[4];
							d_tds_chk_temp = DispUartRxBuffer[5];
							d_tds_chk_temp <<= 8;
							d_tds_chk_temp += DispUartRxBuffer[6];
              Write_TDS_CheckValue(0,d_tds_chk_temp);							
							if (g_TestMode_Step == C_FacTest_TDSIN){
								if (DispUartRxBuffer[10] == c_TDSREF_Save){
                   g_TDSIn_Ref_EE = d_tds_chk_temp;									
								}							
							}     
							
							d_tds_chk_temp = DispUartRxBuffer[7];
							d_tds_chk_temp <<= 8;
							d_tds_chk_temp += DispUartRxBuffer[8];
							Write_TDS_CheckValue(1,d_tds_chk_temp);	
							if (g_TestMode_Step == C_FacTest_TDSOUT){              
								if (DispUartRxBuffer[10] == c_TDSREF_Save){
									 g_TDSOut_Ref_EE = d_tds_chk_temp;
								}							
							}														
							g_FilterAcc_CMD = DispUartRxBuffer[9];
							if (g_keyACCcmd & C_Disp_AccT)
							{//按键时间加速
								g_FilterAcc_CMD |= C_Disp_AccT;
							}
							if (g_keyACCcmd & C_Disp_AccF)
							{//按键流量加速
								g_FilterAcc_CMD |= C_Disp_AccF;
							}							
              if((g_FilterAcc_CMD & C_Disp_AccT) == C_Disp_AccT){
								if (!f_T_Acc_CMD){
									g_F1.sec = 0;
									g_F2.sec = 0;
//                  g_F3.sec = 0;									
									f_T_Acc_CMD = 1;
								}
							}	
							else{
									f_T_Acc_CMD = 0;
								}
							
							if((g_FilterAcc_CMD & C_Disp_AccF) == C_Disp_AccF){
								if (!f_F_Acc_CMD){
									g_F1.Liter = 0;
									g_F2.Liter = 0;										
									f_F_Acc_CMD = 1;
								}
							}	
							else{
								f_F_Acc_CMD = 0;
							}															
							/*判断厂测小板通讯成功*/
              g_fac_uart_ok_f = 1; 							
						}
						else
						{
							if (DispUartRxBuffer[3] == C_SLAVE2_ADDR)
							{
								g_Tap_SW = DispUartRxBuffer[7];
								s_UartRxLost_Timer = 0;
							}
							/*取命令字*/
							d_GetDataCmd = DispUartRxBuffer[4]&0x7F;
							/*帧长*/
							DispUartTxBuffer[2] = C_DISPTXDATA_LEN;
							DispUartTxBuffer[3] = DispUartRxBuffer[3]|C_UARTGET;
							DispUartTxBuffer[4] = d_GetDataCmd;
							if (d_GetDataCmd == c_UartCmd1_addr){
								PutWordTo_DispTxBuff(g_F1.flow,g_F2.flow,0,0);
							}
							else if (d_GetDataCmd == c_UartCmd2_addr){
								PutWordTo_DispTxBuff(g_F1.time_h,g_F2.time_h,0,0);
							}
							else if (d_GetDataCmd == c_UartCmd3_addr){
								s_TapTds_Temp = g_TdsOut_Dis;
								if (s_TapTds_Temp >= 999)
								{//TDS十位采用四舍五入处理
									s_TapTds_Temp += 50;
									if (s_TapTds_Temp >= 9999)
									{
										s_TapTds_Temp = 9999;
									}
								}
								PutWordTo_DispTxBuff(0,0,s_TapTds_Temp,TDSOUT_Param.Temperature);
							}
							else if (d_GetDataCmd == c_UartCmd5_addr){
								d_AD_temp = Get_WaterLeak_12bitAD();
								PutWordTo_DispTxBuff(0,d_AD_temp,0,0);	
							}
							else if (d_GetDataCmd == c_UartCmd7_addr){
								PutWordTo_DispTxBuff(0,0,0,0);
							}
							else if (d_GetDataCmd == c_UartCmd13_addr){
								DispUartTxBuffer[5] = (uint8_t)(g_F1.flow>>8);
								DispUartTxBuffer[6] = (uint8_t)(g_F1.flow);
								DispUartTxBuffer[7] = (uint8_t)(g_F2.flow>>8);
								DispUartTxBuffer[8] = (uint8_t)(g_F2.flow);
								DispUartTxBuffer[9] = 0x00;
								DispUartTxBuffer[10] = 0x00;
//								DispUartTxBuffer[9] = (uint8_t)(g_F3.flow>>8);
//								DispUartTxBuffer[10] = (uint8_t)(g_F3.flow);
								DispUartTxBuffer[11] = 0x00;
								DispUartTxBuffer[12] = 0x00;
							}								
							else if (d_GetDataCmd == c_UartCmd14_addr){
								DispUartTxBuffer[5] = C_RadioBuff_0x0E[7];
								DispUartTxBuffer[6] = C_RadioBuff_0x0E[6];
								DispUartTxBuffer[7] = C_RadioBuff_0x0E[5];
								DispUartTxBuffer[8] = C_RadioBuff_0x0E[4];
								DispUartTxBuffer[9] = C_RadioBuff_0x0E[3];
								DispUartTxBuffer[10] = C_RadioBuff_0x0E[2];
								DispUartTxBuffer[11] = C_RadioBuff_0x0E[1];
								DispUartTxBuffer[12] = C_RadioBuff_0x0E[0];
							}
							else if (d_GetDataCmd == c_UartCmd15_addr){
								DispUartTxBuffer[5] = C_RadioBuff_0x0F[7];
								DispUartTxBuffer[6] = C_RadioBuff_0x0F[6];
								DispUartTxBuffer[7] = C_RadioBuff_0x0F[5];
								DispUartTxBuffer[8] = C_RadioBuff_0x0F[4];
								DispUartTxBuffer[9] = C_RadioBuff_0x0F[3];
								DispUartTxBuffer[10] = C_RadioBuff_0x0F[2];
								DispUartTxBuffer[11] = C_RadioBuff_0x0F[1];
								DispUartTxBuffer[12] = C_RadioBuff_0x0F[0];
							}	
              else if(d_GetDataCmd == c_UartCmd16_addr)
							{
								DispUartTxBuffer[5] = C_RadioBuff_0x10[7];
								DispUartTxBuffer[6] = C_RadioBuff_0x10[6];
								DispUartTxBuffer[7] = C_RadioBuff_0x10[5];
								DispUartTxBuffer[8] = C_RadioBuff_0x10[4];
								DispUartTxBuffer[9] = C_RadioBuff_0x10[3];
								DispUartTxBuffer[10] = C_RadioBuff_0x10[2];
								DispUartTxBuffer[11] = C_RadioBuff_0x10[1];
								DispUartTxBuffer[12] = C_RadioBuff_0x10[0];								
							}								
						  DispUartTxBuffer[13] =  DispUartTxBuffer[5] + DispUartTxBuffer[6] + DispUartTxBuffer[7] + DispUartTxBuffer[8] + 
												DispUartTxBuffer[9] + DispUartTxBuffer[10] + DispUartTxBuffer[11]+ DispUartTxBuffer[12];
						  DispUartTxBuffer[14] = 0xAA+0x55 + DispUartTxBuffer[2] + DispUartTxBuffer[3]+ DispUartTxBuffer[4] + DispUartTxBuffer[13];
							UartTx_Enable(C_DISPTXDATA_LEN,C_DISPRXCMD_LEN);
						}
					}
				}
			}
		}
//	}
}

/*
*@description:每60ms轮训一个从机地址
*@param:none
*@param:
*@return:none
};
*/
void UartScan_Slave_fun(uint8_t Slave_addr)
{
	DispUartTxBuffer[0] = 0xAA;
	DispUartTxBuffer[1] = 0x55;
	DispUartTxBuffer[2] = C_DISPTXCMD_LEN;				 // 帧长	
	DispUartTxBuffer[3] = Slave_addr|C_UARTBUILD;  // 发送从机地址 + 建立连接命令	
	DispUartTxBuffer[4] = g_State_Work;            // 驱动板工作状态
	DispUartTxBuffer[5] = g_State_SW;              // 驱动板开关信号
	DispUartTxBuffer[6] = g_Error_Flag;            // 机器故障
  if (F_WaterOverTime){                          // 超时预警
		DispUartTxBuffer[6] |= cf_Error1;
	}
  DispUartTxBuffer[7] = DispUartTxBuffer[4] + DispUartTxBuffer[5] + DispUartTxBuffer[6];	// 有效数据的校验和
	DispUartTxBuffer[8] = 0xAA+0x55 + DispUartTxBuffer[2] + DispUartTxBuffer[3] + DispUartTxBuffer[7];	 // 所有数据的校验和	
	UartTx_Enable(C_DISPTXCMD_LEN,C_DISPRXCMD_LEN);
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
	xdata uint16_t d_WaterAD_temp = 0;
	d_WaterAD_temp = Get_WaterLeak_12bitAD();
//	xdata uint16_t tds_chk_temp;
	DispUartTxBuffer[0]  = 0xAA;
	DispUartTxBuffer[1]  = 0x55;
	DispUartTxBuffer[2]  = c_FACTESTTXLEN;					        // 帧长,这边的帧长不能改,要改的话要改厂测板
	DispUartTxBuffer[3]  = C_SLAVE5_ADDR|C_UARTBUILD;		    // 发送从机地址
	DispUartTxBuffer[4] =  s_FacTest_TxDataAddr;
	if (s_FacTest_TxDataAddr == 1){
		DispUartTxBuffer[5] = 0;
		DispUartTxBuffer[6] = C_PRODUC_SPEC;	
		DispUartTxBuffer[7] = C_SOFTWAREVERSION;
		DispUartTxBuffer[8] = 0X00;
		DispUartTxBuffer[9] = 0X00; 
//		DispUartTxBuffer[10] = 0x00;
//		DispUartTxBuffer[11] = g_Autufactory_step;
		DispUartTxBuffer[10] = (uint8_t)(g_F1.flow>>8); //滤芯1流量高字节
		DispUartTxBuffer[11] = (uint8_t)(g_F1.flow);  //滤芯1流量低字节
		
		s_FacTest_TxDataAddr = 2;
	}
	else if(s_FacTest_TxDataAddr == 2){
//		tds_chk_temp = Get_TDS_CheckValue(1);
		DispUartTxBuffer[5] = (uint8_t)(TDSIN_Param.TDS_Value>>8);
		DispUartTxBuffer[6] = (uint8_t)(TDSIN_Param.TDS_Value);	
		DispUartTxBuffer[7] = (uint8_t)(TDSOUT_Param.TDS_Value>>8);                  
		DispUartTxBuffer[8] = (uint8_t)(TDSOUT_Param.TDS_Value);                 
		DispUartTxBuffer[9] = (uint8_t)(g_TDSOut_Ref_EE>>8);                   
		DispUartTxBuffer[10] =(uint8_t)(g_TDSOut_Ref_EE);                             
		DispUartTxBuffer[11] = g_Error_Flag; 
//		DispUartTxBuffer[11] = g_test_tds_chk;
    s_FacTest_TxDataAddr = 3;		
	}
	else if(s_FacTest_TxDataAddr == 3){
		DispUartTxBuffer[5] = 0x00;
		DispUartTxBuffer[6] = (uint8_t)(TDSOUT_Param.Temperature);
//		DispUartTxBuffer[7] = (uint8_t)(g_WaterTime_pulse>>8);
//		DispUartTxBuffer[8] = (uint8_t)(g_WaterTime_pulse);
		DispUartTxBuffer[7] = (uint8_t)(g_F1.time_h>>8); //滤芯1时间高字节
		DispUartTxBuffer[8] = (uint8_t)(g_F1.time_h); //滤芯1时间低字节
//		DispUartTxBuffer[9] = (uint8_t)(g_SingClenWat_pulse >> 8);
//		DispUartTxBuffer[10] = (uint8_t)(g_SingClenWat_pulse);
		DispUartTxBuffer[9] = (uint8_t)(g_F1.flow>>8); //滤芯1流量高字节
		DispUartTxBuffer[10] = (uint8_t)(g_F1.flow);  //滤芯1流量低字节
		DispUartTxBuffer[11] = 0x00;
		s_FacTest_TxDataAddr = 4;
	}
	else if(s_FacTest_TxDataAddr == 4){
		DispUartTxBuffer[5] = g_State_Work;
		DispUartTxBuffer[6] = g_Cmd_Work;
		DispUartTxBuffer[7] = 0x00;
		DispUartTxBuffer[8] = 0x00;
		DispUartTxBuffer[9] = 0x00;
		DispUartTxBuffer[10] = 0x00;
		DispUartTxBuffer[11] = 0x00;
	  s_FacTest_TxDataAddr = 5;	
	}
	else if(s_FacTest_TxDataAddr == 5){
//		tds_chk_temp = Get_TDS_CheckValue(0);
		DispUartTxBuffer[5] = (uint8_t)(g_TDSIn_Ref_EE>>8);                   
		DispUartTxBuffer[6] =(uint8_t)(g_TDSIn_Ref_EE);  
		DispUartTxBuffer[7] =(uint8_t)(TDSOUT_Param.Temperature);	
		DispUartTxBuffer[8] =(uint8_t)(TDSOUT_Param.Temperature);
		DispUartTxBuffer[9] = 0x00;
		DispUartTxBuffer[10] = 0x00;
		DispUartTxBuffer[11] = 0;
		s_FacTest_TxDataAddr = 1;
	}
	DispUartTxBuffer[12] = DispUartTxBuffer[0] + DispUartTxBuffer[1] + DispUartTxBuffer[2]  + DispUartTxBuffer[3] + \
							  DispUartTxBuffer[4] + DispUartTxBuffer[5] + DispUartTxBuffer[6]  + DispUartTxBuffer[7] + \
							  DispUartTxBuffer[8] + DispUartTxBuffer[9] + DispUartTxBuffer[10] + DispUartTxBuffer[11];	 // 所有数据的校验和	
	UartTx_Enable(c_FACTESTTXLEN,C_DISPRXCMD_LEN);
}

/*
*@description:装载16位的发送数据
*@param:none
*@param:
*@return:none
};
*/
void	PutWordTo_DispTxBuff(uint16_t d_TxDataW3,uint16_t d_TxDataW2,uint16_t d_TxDataW1,uint16_t d_TxDataW0)
{
		DispUartTxBuffer[5] =  (uint8_t)(d_TxDataW3 >> 8);	// 数据7 H
		DispUartTxBuffer[6] =  (uint8_t)(d_TxDataW3);			// 数据6
		DispUartTxBuffer[7] =  (uint8_t)(d_TxDataW2 >> 8);	// 数据5 H
		DispUartTxBuffer[8] =  (uint8_t)(d_TxDataW2);			// 数据4
		DispUartTxBuffer[9] =  (uint8_t)(d_TxDataW1 >> 8);			// 数据3
		DispUartTxBuffer[10] = (uint8_t)(d_TxDataW1);			// 数据2
		DispUartTxBuffer[11] = (uint8_t)(d_TxDataW0 >> 8);			// 数据1
		DispUartTxBuffer[12] = (uint8_t)(d_TxDataW0);			// 数据0
}



