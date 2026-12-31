/*************************************************
Copyright: chipsun 2020
File name: mainbord_uart_protocol.h
Author: 
Version: V00
Description:与主板通讯协议层

Others:
Log:20200611 初版
*************************************************/
#ifndef MAIN_faucet_PROTOCOL_H
#define MAIN_faucet_PROTOCOL_H
/*include------------------------------------------------------------*/
#include "..\MCU_DRV\inc\drv_uart1.h"

/*define-------------------------------------------------------------*/
/*串口发送配置*/
#define DISCOM_TX1_DATABUF  UART1_BUF       //发送缓存寄存器
#define DISCOM_TX1_ISR_EN   UART1_TX_IE_EN  //发送中断开启
#define DISCOM_TX1_ISR_DN   UART1_TX_IE_DN  //发送中断关闭
#define DISCOM_TX1_IRFLAG_CLR UART1_TX_FLAG_CLR //清中断标志位


// uart1 define //
#define UART1_RX_DATABUF	UART1_BUF					//UART1.接收数据缓存器
#define UART1_TX_DATABUF	UART1_BUF					//UART1.发送数据缓冲器

#define UART1_TX_ISR_EN		(UART1_CON2 |= 0x08)		//UART1.TX中断.开
#define UART1_TX_ISR_DN		(UART1_CON2 &= ~0x08)		//UART1.TX中断.关
#define UART1_TX_IRFLAG_CLR	(UART1_STATE = 0x0F)		//UART1.TX clear flag
#define UART1_RX_IRFLAG_CLR	(UART1_STATE = 0x17)		//UART1.RX clear flag


#define C_TXD_SIZE_MAX		(27)	// 发送数据.帧长最大值
#define C_RXD_SIZE_MAX		(13)	// 接收数据.帧长最大值
#define C_RXD_SIZE_MIN		(1)		// 接收数据.帧长最小值 (0xAA+length+data...+checksum+0x55)


#define	UART_TAP_STAR1_CODE		C_UART_START_CODE	//Tap.帧头
#define	UART_TAP_STAR2_CODE		C_UART_END_CODE		//Tap.帧尾

#define	UART_DUST_CONVEY_FHE_LEN		13		// 
#define	UART_DUST_RECV_HEADER_CODE		0x03		// Dust.接收的帧头


//水量按键常量
#define C_WaterYield_ALL 0    //
#define	C_WaterYield_05L  1   //0.5L
#define	C_WaterYield_1_5L  2  //1.5L
#define	C_WaterYield_3L  3  //3L
#define	C_WaterYield_5L  4 //5L


#define C_WaterLife_OFF   2
#define C_WaterLife_ON   1


#define C_DrinkingWater_OFF   2
#define C_DrinkingWater_ON   1

#define C_OutWater_OFF   2
#define C_OutWater_ON   1
		


#define	c_Rx_OverTimer_Max		(10*UARTSCAN_TIMEBASE_MS)		// 接收自动退出时间最大值
//#define	c_UartRxLost_Timer		(3000/UARTSCAN_TIMEBASE_MS) 	// n*5ms 3s
//#define	c_DispTxTask_Time_Max	(1000/UARTSCAN_TIMEBASE_MS)		// 循环最大值1s

extern xdata uint8_t s_KEY_VALUE;


//extern xdata uint8_t WaterYield_KEY_Cnt;  //水量触摸按键计数
extern xdata uint8_t g_LifeWater ;// 0 表示关闭  1生活水、2直饮水切换变量

extern bit g_F_OutWater ;        //出水标志 0 不出水  1出水
extern bit g_F_TX1_EN;
extern bit g_F_RX_Error;        //通信错误标志
extern bit g_Pwer_FaucetBuz;    //龙头上电蜂鸣器鸣叫一声

extern xdata  uint8_t g_WaterYield_KEY_Cnt ;  //水量触摸按键计数
extern xdata  uint8_t g_DrinkingWater_KEY_Cnt ;  //直饮水量触摸按键计数
extern xdata  uint8_t g_WaterLife_KEY_Cnt ;  //生活水量触摸按键计数

extern xdata uint8_t g_OutWaterYield_Buf[5] ;  //出水量数组


/*Global Variable-------------------------------------------*/
extern xdata uint8_t g_LED1_Display ;			// 第一个数码显示值
extern xdata uint8_t g_LED2_Display ;			// 第二个数码显示值
extern xdata uint8_t g_LED3_Display ;			// 第三个数码显示值
extern xdata uint8_t g_LED_Liangdu ;			// 三个数码的亮度
extern xdata uint8_t g_LED22_5L ;			    // 5L 图标
extern xdata uint8_t g_LED23_3L ;			    // 3L 图标
extern xdata uint8_t g_LED24_1_5L ;			    // 1.5L 图标
extern xdata uint8_t g_LED25_0_5L ;			    //0.5L 图标
extern xdata uint8_t g_LED26_RawWaterTDS ;			    //原水tds图标
extern xdata uint8_t g_LED27_FilterRed ;			    //滤芯红灯图标
extern xdata uint8_t g_LED28_FilterYellow ;			    //滤芯黄灯图标
extern xdata uint8_t g_LED29_DrinkingWaterTDS ;			    //直饮tds水图标
extern xdata uint8_t g_LED30_FilterBlue ;			      //滤芯蓝灯
extern xdata uint8_t g_LED32_WaterYield ;			      //出水量开关图标
extern xdata uint8_t g_LED33_WaterLife;			      //生活水量开关图标
extern xdata uint8_t g_LED34_DrinkingWater;			      //直饮水量开关图标
extern xdata uint8_t g_LED35_OutWater ;			      //出水开关图标
extern xdata uint8_t g_Buzzer_EN ;			      //
extern xdata   uint8_t g_OutWaterYield_LED_fun ; //出水量图标显示变量
extern xdata uint8_t g_Work_Mode ;			      //工作状态

extern void Uart_Ram_Init(void);
uint16_t factory_crc16 (uint8_t *bufData, uint16_t buflen);
extern void Faucet_Key_Serve();
extern void Uart1_TX_Serve_mainloop(void);
extern void Uart1_RX_Serve_mainloop(void);
extern	void Uart1_Rx_IR_Callback_fun(uint8_t rx_data);	//UART1.返回串口的接收数据 (中断调用)
extern	void Uart1_Tx_IR_Callback_fun(void);			//UART1.发送函数 (中断调用)
void Tx1_IR_Callback_fun(void);
extern void Dust_Uart_Linklost_fun(void);
/*主函数循环调用*/
void Uart1_Serve_mainloop(void);

#endif

