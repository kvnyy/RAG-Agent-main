//*****************************************************************************************************************	
#ifndef _DUST_UART_h_
#define _DUST_UART_h_
//*****************************************************************************************************************	
#define UART_BUF					UART0_BUF

//接收发送数据的最大长度
//*****************************************************************************************************************	
#define				L_RX_LENGTH						20																				
#define				L_TX_LENGTH						5

#define				First_Data						0x11

//*****************************************************************************************************************	
extern xdata unsigned char UR0TimeMS;
extern xdata unsigned char PMLevel;
extern xdata unsigned char DustVCC_Count;
extern xdata unsigned char Dust1SCount;

extern xdata unsigned int  PM2D5Valve;			//PM2.5数据
extern xdata unsigned int  PM2D5Valve2;			//PM2.5数据

//*****************************************************************************************************************	
extern bit F_DustERR;
extern bit F_Display_PM;



//*****************************************************************************************************************	
void SendingData0(void);
void SendData0(void);
void ReceiveData0(void);
void DUST_UART_Mainloop();
void Level_Manage();
void Dust_PWM_Mode();

#endif

