///*************************************************
//Copyright: chipsun 2020
//File name: mainbord_uart_protocol.c
//Author: 
//Version: V00
//Description:与主板通讯协议层

//Others:
//Log:20200611 初版
//*************************************************/
///*include--------------------------------------------------------------------*/
 #include "MCU_Init.h"
 #include "..\USER_HALL\inc\api_hlpress_sw.h"
 #include "..\USER_HALL\inc\api_faucet_protocol.h"
 #include "..\USER_APP\inc\app_work_statues.h"
 #include "..\USER_APP\inc\app_error_deal.h"
 #include "..\USER_APP\inc\app_filter_deal.h"
 #include "..\USER_APP\inc\app_key_deal.h"
 #include "..\USER_APP\inc\app_buzz_deal.h"
 #include "..\USER_APP\inc\app_data_keep.h"
 #include "..\USER_APP\Inc\app_tds_cal.h"
 #include "..\USER_APP\inc\app_factory_test.h" 
 #include "..\USER_APP\inc\app_ui_display.h"
 #include "..\USER_HALL\inc\api_hlpress_sw.h"
 #include "..\USER_HALL\inc\api_faucetbuzzer_drv.h"
///*define---------------------------------------------------------------------*/
///*时基*/

#define UARTSCAN_TIMEBASE_MS	(10)		// 10ms.时基

#define C_PWER_ON_DLYTIME   50        //龙头上电蜂鸣器鸣叫延时

//上传给龙头指令
enum
{
	 C_LONGTOU_ORDER0_03 = 0x03,   
	 C_LONGTOU_ORDER1_10 = 0x10,
	 C_LONGTOU_ORDER2_9d = 0x9d,
	 C_LONGTOU_ORDER3_08 = 0x08,
	 C_LONGTOU_ORDER4_00 = 0x00,
	 C_LONGTOU_ORDER5_09 = 0x09,
	 C_LONGTOU_ORDER6_12 = 0x12,
	                         
};

//发送数组的下标
enum
{
	 C_LONGTOU_ORDER0 = 0,   
	 C_LONGTOU_ORDER1, 
	 C_LONGTOU_ORDER2, 
	 C_LONGTOU_ORDER3,
	 C_LONGTOU_ORDER4 ,
	 C_LONGTOU_ORDER5, 
	 C_LONGTOU_ORDER6,
	 C_LONGTOU_ORDER7_LED1,
	 C_LONGTOU_ORDER8_LED2,
	 C_LONGTOU_ORDER9_LED3,
	 C_LONGTOU_ORDER10_LED_Liangdu,
	 C_LONGTOU_ORDER11_LED22_5L,
	 C_LONGTOU_ORDER12_LED23_3L,
	 C_LONGTOU_ORDER13_LED24_1_5L,
	 C_LONGTOU_ORDER14_LED25_0_5L,
	 C_LONGTOU_ORDER15_LED26_RawWaterTDS,
	 C_LONGTOU_ORDER16_LED27_FilterRed,
	 C_LONGTOU_ORDER17_LED28_FilterYellow,
	 C_LONGTOU_ORDER18_LED29_DrinkingWaterTDS,
	 C_LONGTOU_ORDER19_LED30_FilterBlue,
	 C_LONGTOU_ORDER20_LED32_WaterYield,
	 C_LONGTOU_ORDER21_LED33_WaterLife,
	 C_LONGTOU_ORDER22_LED34_DrinkingWater,
	 C_LONGTOU_ORDER23_LED35_OutWater, 
	 C_LONGTOU_ORDER24_LED36_Buzzer_EN,
	 C_LONGTOU_ORDER25_CHECKSUM1,
	 C_LONGTOU_ORDER26_CHECKSUM2,
	 
	 C_LONGTOU_ORDER27_DATALONG,
	 
};

///*命令字*/
enum
{
	c_Uart_KEY_VALUE  = 0x04,				  // 按键值
	
};





typedef struct
{
	uint8_t Send_Data[C_TXD_SIZE_MAX];		//Tx.发送数据.数组
	uint8_t Send_Data_Len;					//Tx.发送数据.帧长度
	uint8_t Send_DataLen_Cnt;				//Tx.发送数据.次数计数
	
	uint8_t Recv_Data[C_RXD_SIZE_MAX];		//Rx.接收数据.数组
	uint8_t Recv_Data_Len;					//Rx.接收数据.帧长度
	uint8_t Recv_DataLen_Cnt;				//Rx.接收数据.次数计数
	
	uint8_t Recv_Data_Buffer[C_RXD_SIZE_MAX];	//Rx.接收数据.备份数组
	uint8_t Recv_Data_OverTimer;				//Rx.接收字符间隔.超时计数器
	uint8_t Rxd_State;						//Rx.接收状态步骤
	uint16_t RxLost_Timer;					//Rx.通讯失联计时 (非必要)
	uint8_t Recv_SecretKey;					//Rx.接收密钥	(抗干扰强,可不要)
	uint8_t Send_SecretKey;					//Tx.发送密钥	(抗干扰强,可不要)
	uint8_t Send_Free_Timer;				//Tx.释放空闲计时
	uint8_t Send_Repeat_Timer;				//Tx.重复发送计时
	
	// 位域定义
	uint8_t b_Rx_State:1;					//Rx.flag.接收数据.状态		//暂不使用
	uint8_t b_Rx_Success:1;					//Rx.flag.接收数据.成功
	uint8_t b_Rx_Normal:1;					//Rx.flag.接收数据.有效
	uint8_t b_Rx_Lost:1;					//Rx.flag.接收数据.丢失
	uint8_t b_Tx_Event:1;					//Tx.flag.发送数据.新事件
	uint8_t b_Tx_Use:1;						//Tx.flag.发送数据.发送中
	uint8_t b_Tx_Timing:1;					//Tx.flag.发送数据.固定频次发送
	uint8_t b_Tx_Host:1;					//Tx.flag.发送数据.主从机制
	uint8_t b_Tx_Idle:1;					//Tx.flag.发送数据.空闲
	
} CS_UART_TypeDef;
//xdata CS_UART_TypeDef Uart_Dust;				//定义串口寄存器.显示板 (uart1)


/*------接收.状态------*/
typedef enum
{
	RXD_STAT_IDLE		= 0x00U,	// 空闲状态.查找帧头 (HEAD)
	RXD_STAT_SIZE		= 0x01U,	// 判断状态.数据帧.长度
	RXD_STAT_RECV		= 0x02U,	// 接收状态.数据缓存
	RXD_STAT_CHECK		= 0x03U,	// 校验状态.等待释放
}RX_CodeStatus_t;

/*------按键.状态------*/
typedef enum
{
	KEY_VALUE_NC  = 0,
	WaterYield_KEY_VALUE1    = 1,			// 水量键龙头发送键值
	WaterLife_KEY_VALUE2	   = 2,	    // 生活键龙头发送键值
	DrinkingWater_KEY_VALUE4 = 4,	    // 直饮键龙头发送键值
	OutWater_KEY_VALUE8		   = 8,	    // 出水键龙头发送键值
}Key_VALUE;



xdata uint8_t g_KEY_VALUE = 0;      //龙头下发的按键值
xdata uint8_t g_LifeWater = 0;      // 0 表示关闭  1生活水、2直饮水切换变量


bit g_F_TX1_EN = 0;    //发送数据标志位
bit g_F_OutWater = 0;  //出水标志 0 不出水  1出水
bit g_F_RX_Error = 0;  //通信错误标志
bit g_Pwer_FaucetBuz = 0;                 //龙头上电蜂鸣器鸣叫一声

xdata uint8_t	g_KEY_VALUE_Old = 0; //旧按键值

xdata  uint8_t g_WaterYield_KEY_Cnt =C_WaterYield_ALL;  //水量触摸按键计数
xdata  uint8_t g_DrinkingWater_KEY_Cnt =0;  //直饮水量触摸按键计数
xdata  uint8_t g_WaterLife_KEY_Cnt =0;  //生活水量触摸按键计数

xdata   uint8_t g_OutWaterYield_Buf[5] ={0,1,3,6,10};  //出水量数组
xdata   uint8_t g_OutWaterYield_LED_fun = 0; //出水量图标显示变量

/*Global Variable-------------------------------------------*/
xdata uint8_t g_LED1_Display = 0x00;			// 第一个数码显示值
xdata uint8_t g_LED2_Display = 0;			// 第二个数码显示值
xdata uint8_t g_LED3_Display = 0;			// 第三个数码显示值
xdata uint8_t g_LED_Liangdu = 0xFF;			// 三个数码的亮度
xdata uint8_t g_LED22_5L = 0;			    // 5L 图标
xdata uint8_t g_LED23_3L = 0;			    // 3L 图标
xdata uint8_t g_LED24_1_5L = 0;			    // 1.5L 图标
xdata uint8_t g_LED25_0_5L = 0;			    //0.5L 图标
xdata uint8_t g_LED26_RawWaterTDS = 0;			    //原水tds图标
xdata uint8_t g_LED27_FilterRed = 0;			    //滤芯红灯图标
xdata uint8_t g_LED28_FilterYellow = 0;			    //滤芯黄灯图标
xdata uint8_t g_LED29_DrinkingWaterTDS = 0;			    //直饮tds水图标
xdata uint8_t g_LED30_FilterBlue = 0;			      //滤芯蓝灯
xdata uint8_t g_LED32_WaterYield = 0;			      //出水量开关图标
xdata uint8_t g_LED33_WaterLife = 0;			      //生活水量开关图标
xdata uint8_t g_LED34_DrinkingWater = 0;			      //直饮水量开关图标
xdata uint8_t g_LED35_OutWater = 0;			      //出水开关图标
xdata uint8_t g_Buzzer_EN = 0;			      //

xdata uint8_t g_Work_Mode = 0;			      //工作状态

//xdata CS_UART_TypeDef Uart_Tap;					//定义串口寄存器.龙头板	(uart0) (接调试TFT显示板)
xdata CS_UART_TypeDef Uart_Dust;				//定义串口寄存器.显示板 (uart1)
/*private Variable---------------------------------------*/
static xdata uint8_t s_WaterYield_KEY_pre = C_WaterYield_ALL; //

static xdata uint8_t LED1_Display_temp = 0;
static xdata uint8_t LED2_Display_temp = 0;
static xdata uint8_t LED3_Display_temp = 0;
	
static xdata uint8_t LED_Liangdu_temp = 0;
static xdata uint8_t LED22_5L_temp = 0;
static xdata uint8_t LED23_3L_temp = 0;
static xdata uint8_t LED24_1_5L_temp = 0;
static xdata uint8_t LED25_0_5L_temp = 0;
static xdata uint8_t LED26_RawWaterTDS_temp = 0;
static xdata uint8_t LED27_FilterRed_temp = 0;
static xdata uint8_t LED28_FilterYellow_temp = 0;
static xdata uint8_t LED29_DrinkingWaterTDS_temp = 0;
static xdata uint8_t LED30_FilterBlue_temp = 0;
static xdata uint8_t LED32_WaterYield_temp = 0;
static xdata uint8_t LED33_WaterLife_temp = 0;
static xdata uint8_t LED34_DrinkingWater_temp = 0;
static xdata uint8_t LED35_OutWater_temp = 0;
static xdata uint8_t Buzzer_EN_temp = 0;

static xdata uint8_t s_Pwer_on_buz_cnt = C_PWER_ON_DLYTIME;

bit s_keylock_pw = 0;   //上电定量按键锁存
//==============================================================================//
/*
 *@Function		: void Uart_Ram_Init(void)
 *@Description	: uart变量.初始化
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//==============================================================================//
void Uart_Ram_Init(void)
{
	xdata uint8_t i;

	for(i = 0; i < C_RXD_SIZE_MAX; i++)
	{

		
		Uart_Dust.Recv_Data[i] = 0;			//Recv.data clr
		Uart_Dust.Recv_Data_Buffer[i] = 0;
	}
	Uart_Dust.Rxd_State = RXD_STAT_IDLE;
		/*龙头的通讯故障延时*/
	Uart_Dust.Recv_Data_OverTimer = c_Rx_OverTimer_Max;
	Uart_Dust.Recv_DataLen_Cnt = 0;

}


//==============================================================================//
/*
 *@Function		: void Uart1_Rx_IR_Callback_fun(uint8_t rx_data)
 *@Description	: UART1.返回串口的接收数据 (中断调用)
 *@param in		: rx_data
 *@param		: none
 *@return		: *Uart_Dust.Recv_Data
 */
//==============================================================================//
void Uart1_Rx_IR_Callback_fun(uint8_t rx_data)
{
	switch(Uart_Dust.Rxd_State)
	{
		case RXD_STAT_IDLE:		
		{
			if ((rx_data == UART_DUST_RECV_HEADER_CODE)&&(Uart_Dust.Recv_DataLen_Cnt == 0))	//CODE1.帧头校验
			{
				Uart_Dust.Recv_DataLen_Cnt = 0;
				Uart_Dust.Recv_Data[Uart_Dust.Recv_DataLen_Cnt] = rx_data;	//数据有效.存放到数组
				Uart_Dust.Recv_DataLen_Cnt ++;			//数组指针+1
				Uart_Dust.Rxd_State = RXD_STAT_SIZE;	//下一个接收状态
			}

			//无效数据则丢弃.0
		}break;
		
		case RXD_STAT_SIZE:		
		{
		
			if (rx_data == UART_DUST_RECV_HEADER_CODE)	//
			{
				Uart_Dust.Recv_Data[Uart_Dust.Recv_DataLen_Cnt] = rx_data;	//数据数组
				 Uart_Dust.Recv_DataLen_Cnt ++;			// 数组指针+1

				Uart_Dust.Rxd_State = RXD_STAT_RECV;	//下一个接收状态
			}
			else						//无效数据则丢弃
			{
				Uart_Dust.Rxd_State = RXD_STAT_IDLE;		//数据丢弃.返回空闲状态
				Uart_Dust.Recv_DataLen_Cnt = 0;
			}
		}break;
		
		case RXD_STAT_RECV:		//02.接收状态.数据缓存
		{
			
				Uart_Dust.Recv_Data[Uart_Dust.Recv_DataLen_Cnt] = rx_data;	//存放到数组
				Uart_Dust.Recv_DataLen_Cnt ++;					//数组指针+1
				
				if (Uart_Dust.Recv_DataLen_Cnt >= UART_DUST_CONVEY_FHE_LEN)	//接收完毕
				{  
					   Uart_Dust.Recv_DataLen_Cnt = 0;
      				Uart_Dust.b_Rx_Success = 1;				//校验通过.成功
 					
				   Uart_Dust.Rxd_State = RXD_STAT_IDLE;
				}

		}
		break;
		
		default:
		{
			Uart_Dust.Rxd_State = RXD_STAT_IDLE;		//其他.返回空闲状态
		}break;
	}

	//Uart_Dust.Recv_Data_OverTimer = c_Rx_OverTimer_Max;		//接收到数据.超时计数器.赋值
}

//==============================================================================//
/*
 *@Function		:uint16_t factory_crc16 (uint8_t *bufData, uint16_t buflen)
 *@Description	: （CRC）计算
 *@param in		: *bufData  buflen
 *@param		: none
 *@return		: TCPCRC;
 */
//==============================================================================//


uint16_t factory_crc16 (uint8_t *bufData, uint16_t buflen)
{
    uint16_t TCPCRC = 0xffff;
    uint16_t POLYNOMIAL = 0xa001;
    uint8_t i, j;
   
    for (i = 0; i < buflen; i++)
    {
        TCPCRC ^= bufData[i];
        for (j = 0; j < 8; j++)
        {
            if ((TCPCRC & 0x0001) != 0)
            {
                TCPCRC >>= 1;
                TCPCRC ^= POLYNOMIAL;
            }
            else
            {
                TCPCRC >>= 1;
            }
        }
    }
    return TCPCRC;
}




void Uart1_RX_Serve_mainloop(void)
{
	 uint16_t Recv_checksum,crc16_checksum=0;
	 static uint8_t receive_size = 0;  //计数接收数据大小变量缓存
	
	if(Uart_Dust.b_Rx_Success)
	{
			Uart_Dust.b_Rx_Success = 0;
		 if((Uart_Dust.Recv_Data[0] = UART_DUST_RECV_HEADER_CODE)&& (Uart_Dust.Recv_Data[1] == UART_DUST_RECV_HEADER_CODE))
			{
				receive_size = sizeof(Uart_Dust.Recv_Data);
		     
		   	Recv_checksum = (Uart_Dust.Recv_Data[receive_size-1]<<8)|(Uart_Dust.Recv_Data[receive_size-2]);
			  crc16_checksum = factory_crc16 (Uart_Dust.Recv_Data,receive_size-2); //11
				if(crc16_checksum == Recv_checksum)
				{
					g_F_RX_Error = 0;
					g_KEY_VALUE = Uart_Dust.Recv_Data[c_Uart_KEY_VALUE];	
					Uart_Dust.Recv_Data_OverTimer = c_Rx_OverTimer_Max;         					
          /*厂测测试龙头串口*/
          g_factap_uart_ok_f = 1;					
				}
			
			}
	 }
}

//------------------------------------------------------------------------------//
/*
 *@Function		: void Dust_Uart_Linklost_fun(void)
 *@Description	: Dust.通讯丢失监测
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//------------------------------------------------------------------------------//
void Dust_Uart_Linklost_fun(void)
{	
	// 
	if (Uart_Dust.Recv_Data_OverTimer != 0)
	{
		Uart_Dust.Recv_Data_OverTimer --;
		
		if (Uart_Dust.Recv_Data_OverTimer == 0)		
		{
			Uart_Dust.Rxd_State = RXD_STAT_IDLE;	//接收超时.返回空闲状态 (接收复位)
			g_F_RX_Error = 1;
			 
		}
	}	
}
//------------------------------------------------------------------------------//
/*
 *@Function		: void Uart1_Tx_Enable_fun(uint8_t sData_TxLen)
 *@Description	: Uart1.启动使能.发送数据帧
 *@param in		: sData_TxLen.数据长度
 *@param		: none
 *@return		: none
 */
//------------------------------------------------------------------------------//
void Uart1_Tx_Enable_fun(uint8_t sData_TxLen)
{
	Uart_Dust.Send_DataLen_Cnt = 1;				//发送指针指向第0位
	UART1_TX_IRFLAG_CLR;						//清.发送标识位
	Uart_Dust.Send_Data_Len = sData_TxLen;		//赋值.发送数据帧长度
	UART1_TX_DATABUF = Uart_Dust.Send_Data[0];	//第1位在启动发送时已装载到发送缓存器中
	UART1_TX_ISR_EN;							//使能UART1.TX中断
}


//==============================================================================//
/*
 *@Function		: void Uart1_Tx_IR_Callback_fun(void)
 *@Description	: UART1.发送函数 (中断调用)
 *@param in		: *Uart_Dust.Send_Data
 *@param		: none
 *@return		: none
 */
//==============================================================================//
void Uart1_Tx_IR_Callback_fun(void)
{
	if (Uart_Dust.Send_DataLen_Cnt < Uart_Dust.Send_Data_Len)
	{
		UART1_TX_DATABUF = Uart_Dust.Send_Data[Uart_Dust.Send_DataLen_Cnt];
		Uart_Dust.Send_DataLen_Cnt ++;	//数组指针+1
		
		if (Uart_Dust.Send_DataLen_Cnt == Uart_Dust.Send_Data_Len)	//发送.结束
		{
			UART1_TX_ISR_DN;			// 关UART1.TX中断
			Uart_Dust.b_Tx_Use = 0;		// 占用发送通道,发送完成释放.
		}
	}
}

//==============================================================================//
/*
 *@Function		:  Uart1_TX_Serve_mainloop(void)
 *@Description	: UART1.发送服务函数 
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//==============================================================================//

void Uart1_TX_Serve_mainloop(void)
{

	xdata uint16_t Check_Sum;
	
	LED1_Display_temp = g_LED1_Display;
	LED2_Display_temp = g_LED2_Display;
	LED3_Display_temp = g_LED3_Display;
	
	LED_Liangdu_temp = g_LED_Liangdu;
	LED22_5L_temp = g_LED22_5L;
	LED23_3L_temp = g_LED23_3L;
	LED24_1_5L_temp = g_LED24_1_5L;
	LED25_0_5L_temp = g_LED25_0_5L;
	LED26_RawWaterTDS_temp = g_LED26_RawWaterTDS;
	LED27_FilterRed_temp = g_LED27_FilterRed;
	LED28_FilterYellow_temp = g_LED28_FilterYellow;
	LED29_DrinkingWaterTDS_temp = g_LED29_DrinkingWaterTDS;
	LED30_FilterBlue_temp = g_LED30_FilterBlue;
	LED32_WaterYield_temp = g_LED32_WaterYield;
	LED33_WaterLife_temp = g_LED33_WaterLife;
	LED34_DrinkingWater_temp = g_LED34_DrinkingWater;
	LED35_OutWater_temp = g_LED35_OutWater;
	Buzzer_EN_temp = g_Buzzer_EN;
  	
  if(g_F_TX1_EN)	
	{
		g_F_TX1_EN = 0;
		Uart_Dust.Send_Data[C_LONGTOU_ORDER0] = C_LONGTOU_ORDER0_03;			//00,CODE1.帧头
		Uart_Dust.Send_Data[C_LONGTOU_ORDER1] = C_LONGTOU_ORDER1_10;				
		Uart_Dust.Send_Data[C_LONGTOU_ORDER2] = C_LONGTOU_ORDER2_9d;
		Uart_Dust.Send_Data[C_LONGTOU_ORDER3] = C_LONGTOU_ORDER3_08;							
		Uart_Dust.Send_Data[C_LONGTOU_ORDER4] = C_LONGTOU_ORDER4_00;
		Uart_Dust.Send_Data[C_LONGTOU_ORDER5] = C_LONGTOU_ORDER5_09;							
		Uart_Dust.Send_Data[C_LONGTOU_ORDER6] = C_LONGTOU_ORDER6_12;	
		 
		Uart_Dust.Send_Data[C_LONGTOU_ORDER7_LED1] = LED1_Display_temp;		
		   
		Uart_Dust.Send_Data[C_LONGTOU_ORDER8_LED2] = LED2_Display_temp;		
					
		Uart_Dust.Send_Data[C_LONGTOU_ORDER9_LED3] = LED3_Display_temp;		
		Uart_Dust.Send_Data[C_LONGTOU_ORDER10_LED_Liangdu] = LED_Liangdu_temp;		
		
		Uart_Dust.Send_Data[C_LONGTOU_ORDER11_LED22_5L] = LED22_5L_temp;		
		Uart_Dust.Send_Data[C_LONGTOU_ORDER12_LED23_3L] = LED23_3L_temp;		
		
		Uart_Dust.Send_Data[C_LONGTOU_ORDER13_LED24_1_5L] = LED24_1_5L_temp;		
		Uart_Dust.Send_Data[C_LONGTOU_ORDER14_LED25_0_5L] = LED25_0_5L_temp;		
		
		Uart_Dust.Send_Data[C_LONGTOU_ORDER15_LED26_RawWaterTDS] = LED26_RawWaterTDS_temp;		
		Uart_Dust.Send_Data[C_LONGTOU_ORDER16_LED27_FilterRed] = LED27_FilterRed_temp;		
		
		Uart_Dust.Send_Data[C_LONGTOU_ORDER17_LED28_FilterYellow] = LED28_FilterYellow_temp;		
		Uart_Dust.Send_Data[C_LONGTOU_ORDER18_LED29_DrinkingWaterTDS] = LED29_DrinkingWaterTDS_temp;		
		
		Uart_Dust.Send_Data[C_LONGTOU_ORDER19_LED30_FilterBlue] = LED30_FilterBlue_temp ;		
		Uart_Dust.Send_Data[C_LONGTOU_ORDER20_LED32_WaterYield] = LED32_WaterYield_temp;		
		
		Uart_Dust.Send_Data[C_LONGTOU_ORDER21_LED33_WaterLife] = LED33_WaterLife_temp;		
		Uart_Dust.Send_Data[C_LONGTOU_ORDER22_LED34_DrinkingWater] = LED34_DrinkingWater_temp;		
		
		Uart_Dust.Send_Data[C_LONGTOU_ORDER23_LED35_OutWater] = LED35_OutWater_temp;	
		Uart_Dust.Send_Data[C_LONGTOU_ORDER24_LED36_Buzzer_EN] = Buzzer_EN_temp;
		
		Check_Sum =  factory_crc16 (Uart_Dust.Send_Data, sizeof(Uart_Dust.Send_Data)-2);//crc16校验

	  Uart_Dust.Send_Data[C_LONGTOU_ORDER25_CHECKSUM1] = (uint8_t)Check_Sum;		
		Uart_Dust.Send_Data[C_LONGTOU_ORDER26_CHECKSUM2] = (uint8_t)(Check_Sum >> 8);	
																												 	
		// 启动数据帧发送
		Uart1_Tx_Enable_fun(C_LONGTOU_ORDER27_DATALONG);				//uart1.启动发送

	}

}

//==============================================================================//
/*
 *@Function		:  Faucet_Key_Serve()
 *@Description	: 按键处理服务函数 
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//==============================================================================//

void Faucet_Key_Serve()
{
  uint8_t  Key_temp = 0;
//  uint16_t Temp = 0;
//	if (!g_Pwer_FaucetBuz)
//	{
//		g_Pwer_FaucetBuz = 1;
//		faucet_BuzzConfig_fun(1,1,1);
//	}
  if (s_Pwer_on_buz_cnt)
  {
		s_Pwer_on_buz_cnt--;
		if (s_Pwer_on_buz_cnt == 0)
		{
			faucet_BuzzConfig_fun(1,1,1);
		}
	}   	
	if(g_KEY_VALUE_Old != g_KEY_VALUE)
	{
		g_KEY_VALUE_Old = g_KEY_VALUE;
  	Key_temp = g_KEY_VALUE;
		if (g_F_Sleep)
		{
			Key_temp = KEY_VALUE_NC;
		}
		g_F_Sleep = 0;
		g_SleepTime = 0;
		faucet_BuzzConfig_fun(1,1,1);		
	}	
  if(!(g_Error_Flag & cf_Error_Work) && (!g_F_RX_Error))  //故障按键不可用
	{	
		if(g_F_PWOER_3S) //膜前冲洗按键都不能用
		{
//			Temp = (g_FClrWarnTimer+g_Force_ClrTimer)/60;  // 冲洗分钟计算
//			if ((g_FClrWarnTimer+g_Force_ClrTimer) % 60)
//			{//
//				Temp += 1;
//			}		 	
		 switch(Key_temp)
		 {
			 case WaterYield_KEY_VALUE1:   //出水量	
          if ((!g_TapClean_sw) && (!g_TapPur_sw))
					{//
            if (s_WaterYield_KEY_pre != C_WaterYield_ALL)
						{//
							if (g_WaterYield_KEY_Cnt == C_WaterYield_ALL)
							{
								s_keylock_pw = 1;
							}
							else
							{
								s_keylock_pw = 0;
							}
						}
						else
						{
							s_keylock_pw = 0;
						}
						/***/
						if (s_keylock_pw)
						{
							g_WaterYield_KEY_Cnt = s_WaterYield_KEY_pre;
						}
						else
						{
							if(++g_WaterYield_KEY_Cnt >=5)
							{
									g_WaterYield_KEY_Cnt = 0;
							}
						}
//						faucet_BuzzConfig_fun(1,1,1);
            s_WaterYield_KEY_pre = 	g_WaterYield_KEY_Cnt;							
					}													
			  break;			 
		 
			case WaterLife_KEY_VALUE2:   //生活水
          if ((!g_TapClean_sw) && (!g_TapPur_sw))
					{	
//           	if (Temp <= 20)
//						{//膜厚冲洗小于等于20min
				      g_LifeWater = 1;
//				      faucet_BuzzConfig_fun(1,1,1);							
//						}							
          }						
			 break;
			
			case DrinkingWater_KEY_VALUE4:  //出水流量到按键才有用
				  if ((!g_TapClean_sw) && (!g_TapPur_sw))
					{
					 g_LifeWater = 2;			
//					 faucet_BuzzConfig_fun(1,1,1);
          }						
			 break;	
			
			case OutWater_KEY_VALUE8:
			 if(g_LifeWater)
			 {
				 g_F_OutWater = ~g_F_OutWater;	
				 if(!g_F_OutWater)
				 {
					 g_WaterYield_KEY_Cnt = 0;
				 }				 
			 }
//			 faucet_BuzzConfig_fun(1,1,1);				 
			 break;			
			 case KEY_VALUE_NC:
				 
			 break;				 
		 }
	 }
 }
 else
	{//故障
		g_F_OutWater = 0;
	}
	/*取水量超了直接断水*/
	if (F_WorkOver_Stop)
	{//超量断水
		F_WorkOver_Stop = 0;
		g_F_OutWater = 0;		
	}
	/*取定量的水*/
	if((F_PurOut_CapOK) ||(F_ClenOut_CapOk)) //如果出水量达到熄灭
	{
		g_WaterYield_KEY_Cnt = 0;
		g_F_OutWater = 0;	
	}
}




