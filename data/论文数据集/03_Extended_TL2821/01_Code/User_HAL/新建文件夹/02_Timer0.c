//*********************************************************************************************************************************************	
// FileName  : Timer0.c
// Project   : 
// Author    : 陈家升
//*********************************************************************************************************************************************	
#include "User_HAL/User_HAL_H/00_User_HAL.h"
#include "User_APP/User_APP_H/00_User_APP.h"
//*********************************************************************************************************************************************	
#if Timer0_EN
//*********************************************************************************************************************************************	
#define 		L_MODEL0  	 			0       				// 13-bit timer
#define 		L_MODEL1  	 			1       				// 16-bit timer
#define 		L_MODEL2   	 			2       				// 8 -bit auto-reload Timer
#define 		L_MODEL3   	 			3       				// Timer 0 acts as two independent 8 bit Timers
//*********************************************************************************************************************************************	
//内振32M	
	#if	Sys_OSC	== OSC_32M
	#define 		L_MODE    	 L_MODEL2   		// select mode of timer0
		
		#if		L_MODE == L_MODEL0
		#define			L_TMOD_VALUE     0x04					//MODE0 13BIT-TIME,Fhosc						
		#define			L_TCON0_VALUE		 0x00					//T0:Fclk = Fhosc/128 = 32M/128
		#define			L_TH0_VALUE			 0xf8					//L_T0_VALUE = 8192(0x2000) - Fclk * T = 8192 - 32M/128 * 1MS = 7942(0x1806)  高三位需置1	 
		#define			L_TL0_VALUE			 0x06					//1K					

		#elif	L_MODE == L_MODEL1

		#define			L_TMOD_VALUE     0x05					//MODE1 16BIT-TIME,Fhosc		
		#define			L_TCON0_VALUE		 0x00				  //T0:Fclk = Fhosc/128 = 32M/128	
		#define			L_TH0_VALUE			 0xfe					//L_T0_VALUE = 65536(0x10000) - Fclk * T = 65536 - 32M/128 * 2MS = 65216(0xfe0c)
		#define			L_TL0_VALUE			 0x0c		

		#elif	L_MODE == L_MODEL2			
		#define			L_TMOD_VALUE     0x06					//MODE2 8BIT-TIME,Fhosc Auto-reload 
		#define			L_TCON0_VALUE		 0x20         //T0:Fclk = Fhosc/32 = 32M/32   1US		 
		#define			L_TH0_VALUE			 0x06					//L_T0_VALUE = 256(0x100) - Fclk * T = 256 - 32M/32 * 250US = 6(0x06)
		#define			L_TL0_VALUE			 0x06					//4K				

		#elif	L_MODE == L_MODEL3
		#define			L_TMOD_VALUE     0x07					//MODE3,TWO 8BIT-TIME
		#define			L_TCON0_VALUE		 0x00    			//T0:Fclk = Fcpu/12 = 16M/12, T0:Fclk = Fhosc/128 = 32M/128	
		#define			L_TH0_VALUE			 0x38					//L_TH0_VALUE =L_TL0_VALUE = 256(0x100) - Fclk * T = 256 - 32M/128 * 150US = 56(0x38) 
		#define			L_TL0_VALUE			 0x06         //L_TL0_VALUE = 256(0x100) - Fclk * T = 256 - 32M/128 * 1MS = 6(0x06)

		#endif
//*********************************************************************************************************************************************	
//内振16M		未使用后续补充
	#elif	Sys_OSC	== OSC_16M
	
//*********************************************************************************************************************************************	
//内振8M		未使用后续补充
	#elif	Sys_OSC	== OSC_8M	
	
//*********************************************************************************************************************************************	
//外振11.0592M    4KHZ
	#elif	Sys_OSC	== OSC_Xtal			
	#define 		L_MODE    	 			L_MODEL1   			// select mode of timer0
//*********************************************************************************************************************************************			
		#if			L_MODE == L_MODEL1		
		#define			L_TMOD_VALUE     	0x05					//MODE1 16BIT-TIME,Fhosc	
		#define			L_TCON0_VALUE		 	0x50				  //T0:Fclk = Fhosc/4 = 11.0592M/4			外部晶振11.0592M
		#define			L_TH0_VALUE			 	0xFD					//L_T0_VALUE = 65536-64874=662   实调250us(理论239us)
		#define			L_TL0_VALUE			 	0x6A					

		#endif
		
	#endif


//*********************************************************************************************************************************************	
//xdata unsigned char PULSE_TIME;
#define I0_TX0				P02
xdata unsigned char Sec250us;
xdata unsigned char Sec250us1;



//*********************************************************************************************************************************************	
//  Timer0 init
//*********************************************************************************************************************************************	
void Initial_T0(void)
{
	TMOD = L_TMOD_VALUE;          // Mode of Timer 0 
	TCON0 = L_TCON0_VALUE;        // T0EXT = Fhosc.
	TH0 = L_TH0_VALUE;            // Initial values
	TL0 = L_TL0_VALUE;						// T0RATE is Fhosc/128 = 250K	
	TR0 = 1;										  // Timer 0 enable
	ET0 = 1;  
#if	 L_MODE == L_MODEL3					//TWO 8BIT-TIME
	ET1 = 1; 											// Timer 1 isr enable
	TR1 = 1;											// enable Timer 1 Run control
#endif                                                   
}

//*********************************************************************************************************************************************	
//  Timer0 ISR   250US  4K    
//*********************************************************************************************************************************************	
void Timer0ISR(void) interrupt ISRTimer0   // Vector @  0x0B
{
//*********************************************************************************************************************************************		
#if	  L_MODE == L_MODEL3 				// if Timer0 is Mode 3,The timer TL0 is controlled by T0		
	TL0 = L_TL0_VALUE;	
#elif L_MODE != L_MODEL2				// if Timer0 is Mode 2, the TL0 will auto reload  
	TH0 = L_TH0_VALUE;          
	TL0 = L_TL0_VALUE;
#endif	
//*********************************************************************************************************************************************		
//debug	
//	I0_TX0  ^= 0x01;
#if HUMI_EN
	HUMI_Pulse();			//如果是走这个分支定时器为250us
#elif  (HUMI_EN == 0)
//如果是走这个分支定时器需要变更为1ms	
	#if DUST_EN 
		Get_Dust_PWM();
	#endif		
	#if _74HC164_EN
		Send164Data();
	#endif	
#endif	
//*********************************************************************************************************************************************		
#if BLDC_EN	
	Motor_FG();
#endif		
}

//*********************************************************************************************************************************************	
//  Timer1 ISR
//*********************************************************************************************************************************************	
	#if L_MODE == L_MODEL3
	void Timer1ISR(void) interrupt ISRTimer1   // Vector @  0x1B
	{ 
		TH0 = L_TH0_VALUE;          // timer1 used

	}
	#endif
#endif