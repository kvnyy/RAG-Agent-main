#ifndef __BF7612CMXX_API_UART_H__
#define __BF7612CMXX_API_UART_H__



#define UART0_EN							0	// 1:使能编译，0:不使能编译
#define UART0_PORT 						UART0_PA//选择UART0映射到(UART0_PA/UART0_PB/UART0_PD)--(PA[0:1]/PB[3:4]/PD[4:5])
#define UART0_CFG_BAUD_RATE   9600 //UART0波特率选择:2400/4800/9600/19200/38400/57600/115200

#define UART1_EN							0	// 1:使能编译，0:不使能编译
#define UART1_CFG_BAUD_RATE  	9600 // UART1波特率选择2400/4800/9600/19200/38400/57600/115200



#define UART_CFG_BUSCLK  		24   // BUSCLK固定频率
#define _CFG_BUSCLK 				(UART_CFG_BUSCLK * 1e6)
#define M_HEX_OF_BR(br)     (_CFG_BUSCLK/(16.0*br))


#define UART0_MODULE_EN 	0x40//使能UART0模块
#define UART0_MULTI 			0x10//使能多处理器通信
#define UART0_RE_EN 			0x20//开启接收使能
#define UART0_STOP_BIT 		0x08//停止位;1:2位；0：1位
#define UART0_SEND_MODE 	0x04//发送数据模式bit[3]：0：八位模式：1：9位模式模式


#define UART0_RX_EN 	0x04
#define UART0_TX_EN 	0x08
#define UART0_RI 			0x08
#define UART0_TI 			0x10
#define UART0_PA 			0
#define UART0_PB 			1
#define UART0_PD 			2


#define UART0_PORT_SET(x) {PERIPH_IO_SEL &= ~(0x18);PERIPH_IO_SEL |= (0x18&(x<<3));}//串口功能及映射选择0-为IO口功能,0选择PA0/1为串口，1选择PB3/4为串口，2/3选择PD4/5为串口
#define UART0_MODULE_SET(x) 	{UART0_CON1 &= ~(0x40);UART0_CON1 |= (0x40&(x<<6));}//UAERT0模块开关,1为开，0为关

#define UART0_RX_IE_SET(x) {UART0_CON2 &= ~(0x04);UART0_CON2 |= (0x04&(x<<2));}//UART0接收中断使能,1为中断使能，0为中断禁止
#define UART0_TX_IE_SET(x) {UART0_CON2 &= ~(0x08);UART0_CON2 |= (0x08&(x<<3));}//UART0发送中断使能,1为中断使能，0为中断禁止
#define UART0_MULTI_SET(x) {UART0_CON1 &= ~(0x10);UART0_CON1 |= (0x10&(x<<4));}//多处理器通信使能,1为使能，0为禁止
#define UART0_RX_EN_SET(x) 		 {UART0_CON1 &= ~(0x20);UART0_CON1 |= (0x20&(x<<5));}//接收使能 ,1为使能，0为禁止
#define UART0_SEND_MODE_SET(x) {UART0_CON1 &= ~(0x04);UART0_CON1 |= (0x04&(x<<2));}//发送数据模式选择 ,1为9位模式模式，0为八位模式

#define UART0_IE_SET IEN2 |= 0x02												//开UART0中断使能
#define UART0_IE_CLR IEN2 &= ~0x02											//关UART0中断使能
#define UART0_IP_SET IPL2  |= 0x02											//设置UART0中断优先级为高
#define UART0_IP_CLR IPL2 &= ~0x02											//设置UART0中断优先级为低
#define UART0_INT_FLAG_CLR IRCON2 &= ~0x02							// 清除UART0中断标志位





#define UART1_BREAK_CHECK_IE_SET(x) 	{SCI_BDH &= ~(0x80);SCI_BDH |= (0x80&(x<<7));}//UART1间隔段中断使能,1为开间隔段中断使能，0为关间隔段中断使能
#define UART1_RXD_EDGE_IE_SET(x) 			{SCI_BDH &= ~(0x40);SCI_BDH |= (0x40&(x<<6));}//UART1RXD活动边沿中断使能,1为开RXD活动边沿中断使能，0为关RXD活动边沿中断使能

#define UART1_MODE_SET(x) 						{SCI_C1 &= ~(0x80);SCI_C1 |= (0x80&(x<<7));}//UART1模式选择,1为循环模式或单线模式，0为双线模式
#define UART1_STOP_MODE_SET(x) 				{SCI_C1 &= ~(0x40);SCI_C1 |= (0x40&(x<<6));}//UART1STOP位模式选择,1为2bits，0为1bit
#define UART1_SINGLE_MODE_SET(x)			{SCI_C1 &= ~(0x20);SCI_C1 |= (0x20&(x<<5));}//UART1_MODE_SET(1)单线模式时，1为TXD引脚有效，0为TXD引脚无效,用于内部
#define UART1_DATA_MODE_SET(x) 				{SCI_C1 &= ~(0x10);SCI_C1 |= (0x10&(x<<4));}//UART1数据模式选择,1为9位模式(第九位位奇偶校验位)，0为8位模式
#define UART1_PARITY_EN_SET(x) 				{SCI_C1 &= ~(0x08);SCI_C1 |= (0x08&(x<<3));}//UART1奇偶校验位使能,1为使能奇偶校验位，0为不使能奇偶校验位
#define UART1_PARITY_SEL(x) 	 				{SCI_C1 &= ~(0x04);SCI_C1 |= (0x04&(x<<2));}//UART1奇偶校验位选择,1为奇校验，0为偶校验
#define UART1_RATE_MATCH_EN(x) 				{SCI_C1 &= ~(0x02);SCI_C1 |= (0x02&(x<<1));}//UART1同步段(0x55)波特率自动匹配使能,1为自适应波特率更新，0为固定配置波特率
#define UART1_CLK_SEL(x) 	 						{SCI_C1 &= ~(0x01);SCI_C1 |= (0x01&(x<<0));}//UART1模块工作时钟使能,1为打开工作时钟，0为关闭并复位模块


#define UART1_TX_EMPTY_IE_SET(x)			{SCI_C2 &= ~(0x80);SCI_C2 |= (0x80&(x<<7));}//UART1发送缓存空中断使能,1为中断使能，0为中断禁止
#define UART1_TX_FINISH_IE_SET(x)			{SCI_C2 &= ~(0x40);SCI_C2 |= (0x40&(x<<6));}//UART1发送缓存完成中断使能,1为中断使能，0为中断禁止
#define UART1_RX_FULL_IE_SET(x)				{SCI_C2 &= ~(0x20);SCI_C2 |= (0x20&(x<<5));}//UART1接收满中断使能,1为中断使能，0为中断禁止
#define UART1_IDLE_IE_SET(x)					{SCI_C2 &= ~(0x10);SCI_C2 |= (0x10&(x<<4));}//UART1空闲路线中断使能,1为中断使能，0为中断禁止
#define UART1_TRANS_EN_SET(x)					{SCI_C2 &= ~(0x08);SCI_C2 |= (0x08&(x<<3));}//UART1发送器使能,1为打开，0为关闭
#define UART1_RECEIVE_EN_SET(x)				{SCI_C2 &= ~(0x04);SCI_C2 |= (0x04&(x<<2));}//UART1接收器使能,1为打开，0为关闭
#define UART1_RWU_SET(x)							{SCI_C2 &= ~(0x02);SCI_C2 |= (0x02&(x<<1));}//UART1接收器唤醒控制,1为接收器处于待机状态，等待唤醒条件，0为接收器正常运行
#define UART1_BREAK_TRANS_SET(x)			{if(x == 1){SCI_C2 |= (0x01);SCI_C2  &= ~(0x01&(x<<0));}}//UART1发送数据流中排入一个间隔段,1为排入一个间隔段(写1和0到该位)，0为不排入一个间隔段


#define UART1_SINGLE_DIR_SET(x)				{SCI_C3 &= ~(0x20);SCI_C3 |= (0x20&(x<<5));}//UART1_MODE_SET(1)单线模式时，1为TXD输出，0为TXD输入
#define UART1_TXD_INV_SET(x)	 				{SCI_C3 &= ~(0x10);SCI_C3 |= (0x10&(x<<4));}//TXD端数据反相设置，1为TXD发送数据反相，0为TXD发送数据不反相
#define UART1_RXD_INV_SET(x)	 				{SCI_C3 &= ~(0x08);SCI_C3 |= (0x08&(x<<3));}//RXD端数据反相设置，1为RXD接送数据反相，0为RXD接送数据不反相
#define UART1_RWU_IDLE_SEL(x)	 				{SCI_C3 &= ~(0x04);SCI_C3 |= (0x04&(x<<2));}//接收唤醒闲置检测，在接收待机状态(RWU = 1)期间，1为检测到闲置字符时设置IDLE位，0为检测到闲置字符时不设置IDLE位
#define UART1_IDLE_SEL(x)	 		 				{SCI_C3 &= ~(0x02);SCI_C3 |= (0x02&(x<<1));}//闲置线路类型，1为停止位后闲置字符计数开始，0为开始位后闲置字符计数开始，计数10位时间(如果data_mode = 1或stop_mode = 1,则分别增加1位时间)
#define UART1_WAKE_SEL(x)	 	   				{SCI_C3 &= ~(0x01);SCI_C3 |= (0x01&(x<<0));}//接收器唤醒方式选择，1为地址标记唤醒，0为闲置路线唤醒

#define UART1_BREAK_TRANS_SIZE(x)	 	  {SCI_S2 &= ~(0x02);SCI_S2 |= (0x02&(x<<1));}//间隔段生成位长度，1为用13位时间发送长度(如果data_mode = 1或stop_mode = 1,则分别增加1位时间)，0为用10位时间发送长度(如果data_mode = 1或stop_mode = 1,则分别增加1位时间)
#define UART1_BREAK_CHECK_EN(x)	 	   	{SCI_S2 &= ~(0x01);SCI_S2 |= (0x01&(x<<0));}//间隔段检测使能，1为在11位时间长度检测(如果data_mode = 1或stop_mode = 1,则分别增加1位时间)，0为不检测



#define UART1_BDL SCI_BDL
#define UART1_BDH SCI_BDH

#define UART1_BUF SCI_D
#define UART1_TF SCI_TF
#define UART1_TE SCI_TE
#define UART1_RI SCI_RI

#define UART1_IE_SET IEN2 |= 0x04													//开UART1中断使能
#define UART1_IE_CLR IEN2 &= ~0x04												//关UART1中断使能
#define UART1_IP_SET IPL2  |= 0x04												//设置UART1中断优先级为高
#define UART1_IP_CLR IPL2 &= ~0x04												//设置UART1中断优先级为低
#define UART1_INT_FLAG_CLR IRCON2 &= ~0x04								// 清除UART1中断标志位




#if(UART0_EN == 1)
extern void UART0_Init(void);
extern void UART0_Send_Word (unsigned int willSendWord);
extern void UART0_Send_Byte (unsigned char willSendByte);
extern void UART0_Send_NByte(uchar n,uchar *nSendByte);  
#endif

#if(UART1_EN == 1)
extern void UART1_Init(void);
extern void UART1_Send_Word (unsigned int willSendWord);
extern void UART1_Send_Byte (unsigned char willSendByte);
extern void UART1_Send_NByte(uchar n,uchar *nSendByte);  
#endif

#if ((UART0_EN == 1)||(UART1_EN == 1))
extern uchar UART_Rece_Check(uchar n,uchar *nCheckByte1,uchar *nCheckByte2); 
#endif

#endif