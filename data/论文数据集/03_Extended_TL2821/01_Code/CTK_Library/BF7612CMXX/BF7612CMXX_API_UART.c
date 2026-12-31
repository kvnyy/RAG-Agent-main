#include ".\CTK_Library\Config.h"

#if ((UART0_EN == 1)||(UART1_EN == 1))
/****************************************************************/
//函数名：uchar UART_Rece_Check(uchar n,uchar *nSendByte)  
//功  能：UART接送校验
//参  数：uchar n:接送校验字节数；uchar *nSendByte：发送数据指针
//返回值：uchar 返回校验值
/****************************************************************/

uchar UART_Rece_Check(uchar n,uchar *nCheckByte1,uchar *nCheckByte2)  
{
	uchar i = 0;
	for(i = 0; i < n; i++)
	{
		if((*(nCheckByte1 + i)) != (*(nCheckByte2 + i)))
		{
				return 1;
		}
	}	
	return 0;
}
#endif

#if (UART0_EN == 1)
		#pragma message "编译,UART0功能"
		/****************************************************************/
		//函数名：void UART0_Send_NByte(uchar n,uchar *nSendByte)  
		//功  能：UART0发送N BYTES
		//参  数：uchar n:发送字节数；uchar *nSendByte：发送数据指针
		//返回值：无
		/****************************************************************/

		void UART0_Send_NByte(uchar n,uchar *nSendByte)  
		{
				uchar i = 0;
				for(i = 0; i < n; i++)
				{
					UART0_Send_Byte(*(nSendByte + i));
				}		
		}

	
	//-----------------------------------------------------------------//
	//函数名称： void UART0_Init(void)  
	//函数功能： UART0初始化
	//输入参数： 无
	//输出参数： 无
	//返 回 值： 无
	//-----------------------------------------------------------------//
	void UART0_Init(void) 
	{ 
			EA = 0;//关总中断；
			UART0_IP_SET;//设置UART0中断优级为高，根据实际应运设置优先级
			UART0_INT_FLAG_CLR;//清除UART0中断标志
			UART0_PORT_SET(UART0_PORT);//串口功能及映射选择0-为IO口功能,0选择PA0/1为串口，1选择PB3/4为串口，2/3选择PD4/5为串口
		
		#if(UART0_PORT == UART0_PA)
			TRISA &= ~0x02;//设置TXD0为输出
			TRISA |= 0x01;//设置RX0为输入
		#elif(UART0_PORT == UART0_PB)
			TRISB &= ~0x10;//设置TXD0为输出
			TRISB |= 0x08;//设置RX0为输入
		#elif(UART0_PORT == UART0_PD)
			TRISD &= ~0x20;//设置TXD0为输出
			TRISD |= 0x10;//设置RX0为输入
		#else

		#endif

		UART0_BDL = (uchar)M_HEX_OF_BR(UART0_CFG_BAUD_RATE);//设置波特率=BUSCLK/(16*(UART_BDH[0:1],UART_BDL))
		UART0_CON2 |= (((((uint)(M_HEX_OF_BR(UART0_CFG_BAUD_RATE)))>>8)&0x03));//设置UART0_BDH[0:1]高两位
		
		UART0_TX_IE_SET(1);//UART0发送中断使能,1为中断使能，0为中断禁止
		UART0_RX_IE_SET(1);//UART0接收中断使能,1为中断使能，0为中断禁止
		UART0_MODULE_SET(1);//UAERT0模块开关,1为开，0为关
		
		UART0_MULTI_SET(0);//多处理器通信使能,1为使能，0为禁止
		UART0_RX_EN_SET(1);//接收使能 ,1为使能，0为禁止
		UART0_SEND_MODE_SET(0);//发送数据模式bit[3]：0：八位模式：1：9位模式模式

		
		TI0 = 0;//清除接收中断标志位
		RI0 = 0;//清除发送中断标志位
		
		UART0_IE_SET;//开UART中断使能				
		
		EA = 1;//开总中断
	}
	
	#pragma disable 
	void UART0_Send_Word(uint willSendWord)   
	{
			UART0_Send_Byte(willSendWord>>8);
			UART0_Send_Byte(willSendWord);
	}
	
	#pragma disable 
	void UART0_Send_Byte(uchar willSendByte)  
	{
			UART0_STATE = 0x0F;//清除发送中断标志位
			UART0_TX_IE_SET(0);//UART0发送中断使能,1为中断使能，0为中断禁止
			UART0_BUF = willSendByte;
			if(UART0_CON1 & 0x40)
			{
				while(TI0 == 0);
				UART0_STATE = 0x0F;//清除发送中断标志位
			}
	}
	
	
	/* 串口0中断服务子程序 */
	void UART0_ISR() interrupt 16
	{    
			unsigned char temp;	
			UART0_INT_FLAG_CLR;//清除UART0中断标志	
	
			if(RI0 == 1)
			{
					UART0_STATE = 0x17;//清除接收中断标志位
					temp = UART0_BUF;
			} 

			if(TI0 == 1)
			{
					UART0_STATE = 0x0F;//清除发送中断标志位
			}   
		
		
	}

#endif
	
#if (UART1_EN == 1)
		#pragma message "编译,UART0功能"
		/****************************************************************/
		//函数名：void UART1_Send_NByte(uchar n,uchar *nSendByte)  
		//功  能：UART1发送N BYTES
		//参  数：uchar n:发送字节数；uchar *nSendByte：发送数据指针
		//返回值：无
		/****************************************************************/

		void UART1_Send_NByte(uchar n,uchar *nSendByte)  
		{
				uchar i = 0;
				for(i = 0; i < n; i++)
				{
					UART1_Send_Byte(*(nSendByte + i));
				}		
		}

	
	//-----------------------------------------------------------------//
	//函数名称： void UART1_Init(void)  
	//函数功能： UART0初始化
	//输入参数： 无
	//输出参数： 无
	//返 回 值： 无
	//-----------------------------------------------------------------//
	void UART1_Init(void) 
	{ 

			EA = 0;//关总中断；
			UART1_IP_SET;//设置UART1中断优级为高，根据实际应运设置优先级
			UART1_INT_FLAG_CLR;//清除UART1中断标志
			TRISB &= ~0x04;
			TRISB |= 0x02;
			UART1_BREAK_CHECK_IE_SET(0);//UART1间隔段中断使能,1为开间隔段中断使能，0为关间隔段中断使能
			UART1_RXD_EDGE_IE_SET(0);//UART1RXD活动边沿中断使能,1为开RXD活动边沿中断使能，0为关RXD活动边沿中断使能
		
			UART1_MODE_SET(0);//UART1模式选择,1为循环模式或单线模式，0为双线模式
			UART1_STOP_MODE_SET(1);//UART1STOP位模式选择,1为2bits，0为1bit
			UART1_SINGLE_MODE_SET(1);//UART1_MODE_SET(1)单线模式时，1为TXD引脚有效，0为TXD引脚无效
			UART1_DATA_MODE_SET(0);//UART1数据模式选择,1为9位模式(第九位位奇偶校验位)，0为8位模式
			UART1_PARITY_EN_SET(0);//UART1奇偶校验位使能,1为使能奇偶校验位，0为不使能奇偶校验位
			UART1_PARITY_SEL(0);//UART1奇偶校验位选择,1为奇校验，0为偶校验
			UART1_RATE_MATCH_EN(0);//UART1同步段(0x55)波特率自动匹配使能,1为自适应波特率更新，0为固定配置波特率
			UART1_CLK_SEL(1);//UART1模块工作时钟使能,1为打开工作时钟，0为关闭并复位模块

			UART1_TX_EMPTY_IE_SET(1);	//UART1发送缓存空中断使能,1为中断使能，0为中断禁止
			UART1_TX_FINISH_IE_SET(0);//UART1发送缓存完成中断使能,1为中断使能，0为中断禁止	
			UART1_RX_FULL_IE_SET(1);//UART1接收满中断使能,1为中断使能，0为中断禁止	
			UART1_IDLE_IE_SET(0);//UART1空闲路线中断使能,1为中断使能，0为中断禁止		
			UART1_TRANS_EN_SET(0);//UART1发送器使能,1为打开，0为关闭			
			UART1_RECEIVE_EN_SET(1);//UART1接收器使能,1为打开，0为关闭		
			UART1_RWU_SET(0);//UART1接收器唤醒控制,1为接收器处于待机状态，等待唤醒条件，0为接收器正常运行					
			UART1_BREAK_TRANS_SET(0);//UART1发送数据流中排入一个间隔段,1为排入一个间隔段(写1后再写0到该位)，0为不排入一个间隔段	


			UART1_SINGLE_DIR_SET(1);//UART1_MODE_SET(1)单线模式时，1为TXD输出，0为TXD输入		
			UART1_TXD_INV_SET(0);	//TXD端数据反相设置，1为TXD发送数据反相，0为TXD发送数据不反相 		
			UART1_RXD_INV_SET(0);//RXD端数据反相设置，1为RXD接送数据反相，0为RXD接送数据不反相	 		
			UART1_RWU_IDLE_SEL(0);//接收唤醒闲置检测，在接收待机状态(RWU = 1)期间，1为检测到闲置字符时设置IDLE位，0为检测到闲置字符时不设置IDLE位	 		
			UART1_IDLE_SEL(0);//闲置线路类型，1为停止位后闲置字符计数开始，0为开始位后闲置字符计数开始，计数10位时间(如果data_mode = 1或stop_mode = 1,则分别增加1位时间)	 		 		
			UART1_WAKE_SEL(0);//接收器唤醒方式选择，1为地址标记唤醒，0为闲置路线唤醒	 	   		

			UART1_BREAK_TRANS_SIZE(0);//间隔段生成位长度，1为用13位时间发送长度(如果data_mode = 1或stop_mode = 1,则分别增加1位时间)，0为用10位时间发送长度(如果data_mode = 1或stop_mode = 1,则分别增加1位时间)
			UART1_BREAK_CHECK_EN(0);//间隔段检测使能，1为在11位时间长度检测(如果data_mode = 1或stop_mode = 1,则分别增加1位时间)，0为不检测	 

			UART1_BDL = (uchar)M_HEX_OF_BR(UART1_CFG_BAUD_RATE);//设置波特率=BUSCLK/(16*(UART1_BDH[4:0],UART1_BDL))
			UART1_BDH |= ((((uint)(M_HEX_OF_BR(UART1_CFG_BAUD_RATE)))>>8)&0x1F);//设置UART1_BDH[4:0]高5位

			
			UART1_IE_SET;//开UART1中断使能				
			EA = 1;//开总中断
	}
	
	#pragma disable 
	void UART1_Send_Word(uint willSendWord)   
	{
			UART1_Send_Byte(willSendWord >> 8);
			UART1_Send_Byte(willSendWord);
	}
	
	#pragma disable 
	void UART1_Send_Byte(uchar willSendByte)  
	{
			SCI_INT_CLR_TF = 1;//写1清除UART1_TF标志位
			SCI_INT_CLR_TE = 1;//写1清除UART1_TE标志位
			SCI_INT_CLR_RF = 1;//写1清除UART1_RF标志位
			UART1_TRANS_EN_SET(1);//UART1发送器使能,1为打开，0为关闭	
			UART1_TX_EMPTY_IE_SET(0);	//UART1发送缓存空中断使能,1为中断使能，0为中断禁止
			if(SCI_C2 & 0x08)
			{
				
				UART1_BUF = willSendByte;
				while(UART1_TF == 0);
				
				SCI_INT_CLR_TF = 1;//写1清除UART1_TF标志位
				SCI_INT_CLR_TE = 1;//写1清除UART1_TE标志位
				SCI_INT_CLR_RF = 1;//写1清除UART1_RF标志位
				
			}
			
	}
	
	
	/* 串口0中断服务子程序 */
	void UART1_ISR() interrupt 17
	{    
			unsigned char temp;	
			
			UART1_INT_FLAG_CLR;//清除UART1中断标志		
				
			if(SCI_C2 & 0x20)
			{
				if(UART1_RI == 1)
				{
						UART1_RI = 0;//清除接收中断标志位
						SCI_INT_CLR_RF = 1;//写1清除UART1_RF标志位
						temp = UART1_BUF;
				}
			}
			
			if(SCI_C2 & 0x80)//开启了发送缓存空为中断
			{
				if(UART1_TE == 1)
				{
						SCI_INT_CLR_TE = 1;//写1清除UART1_TE标志位
						
				} 
			}
			
			if(SCI_C2 & 0x40)//开启了发送缓完成为中断
			{
				if(UART1_TF == 1)
				{
						SCI_INT_CLR_TF = 1;//写1清除UART1_TF标志位6
				}   
			}
	}

#endif

