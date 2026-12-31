#include "Config.h"
#include "..\MCU_DRV\inc\drv_pwm2.h"
#include "..\MCU_DRV\inc\drv_uart0.h"
#include "..\MCU_DRV\inc\drv_uart1.h"
#include "..\MCU_DRV\inc\drv_uart2.h"
#include "..\MCU_DRV\inc\drv_adc.h"
#include "..\MCU_DRV\inc\drv_highlowsw.h"
#include "..\MCU_DRV\inc\drv_valve.h"
#include "..\MCU_DRV\inc\drv_flow_gpio.h"
#include "..\MCU_DRV\inc\drv_eep.h"
#include "..\MCU_DRV\inc\drv_led_gpio.h"

/*上电的时候利用蜂鸣器拉一下电*/
/*断电的时候电压会回拉一下*/
static uint16_t s_pwdly_a = 954;
static uint16_t s_pwdly_b = 0;

/*上电蜂鸣器拉高*/
void pwdy_time_fun(uint16_t ms)//1--1ms@12MHz;10-10.05ms@12MHz;100-100ms@12MHz;1000-1000ms
{  
	s_pwdly_b = ms;
	PH7 = 1;
	for (s_pwdly_b = ms; s_pwdly_b > 0; s_pwdly_b--)
	{
		for (s_pwdly_a = 954; s_pwdly_a > 0; s_pwdly_a--)
		{
			WDT_CTRL = 0x07;
		} 
	}	
	PH7 = 0;
}
/**
* @fn void CFG_Check(void)
* @brief 配置字对比判断(对应MCU02芯片)
* @param 无
* @retval 无
*/
		 
void CFG_Check(void)
{   
	unsigned char i = 0;
	unsigned char code add_cfg_Bit[14] = {0x0E,0xFF,0x1F,0xFF,0x3F,0xFF,0x3F,0x1F,0x3E,0xEF,0xFF,0xFF,0x7F,0x07};
	unsigned int code cfg_addr[14] = 		 {0x81FF,0x41FF,0x41FD,0x41FB,0x41F9,0x41F7,0x41F5,0x41F3,0x41F1,0x41EF,0x81FE,0x81FD,0x41ED,0x41EB};
	
	EA = 0;//关总中断
	for(i = 0; i < 14;i++)
	{
		SPROG_CMD = 0x88;
		SPROG_ADDR_H = cfg_addr[i]>>8;
		SPROG_ADDR_L =  cfg_addr[i];
		REG_ADDR = i;
		if((SPROG_RDATA&add_cfg_Bit[i]) != (REG_DATA&add_cfg_Bit[i]))
		{
			SOFT_RST = 0x55;	
		}	
	}
	
	
	SPROG_CMD = 0;
	SPROG_ADDR_H = 0;
	SPROG_ADDR_L = 0;
	
	P2_XH = 0;//使用MOVX 操作PDATA区时，P2_XH清0
	EA = 1;//开总中断	
}


/**
* @fn void Delay_Us(uint us)
* @brief 延时为几us
* @param us：	延时的微秒数
* @retval 无
*/
#if(DELAY_US_EN == 1)
#pragma message "编译，void Delay_Us(uint us)"  
void Delay_Us(uint us)//1--2.38us@12MHz;10-11.8us@12MHz;100-106us@12MHz;1000-1.045ms
{
	for (; us > 0; us--)
	{	
		WDT_CTRL = 0x07;
	}		
}
 
#endif

/**
* @fn void Bor_Init(void)
* @brief BOR初始化
* @param 无
* @retval 无
*/
void Bor_Init(void) 
{
		
		BOR_DELAY_SET(1);//0延时1，1延时2;(延时参数见规格书)
		BOR_VTH_SET(2);//BOR阈值选择:0/1:2.3V,2:2.8V,3:3.3V,4:3.7V,5/6/7:4.2V
		
}


/**
* @fn void Set_Sys_Clk(void)
* @brief 系统时钟设置
* @param 无
* @retval 无
*/
void Set_Sys_Clk(void) 
{
		SYS_CLK_SET(SYS_CLK);//(0--12Mhz,1--08Mhz,2--04Mhz,3--01Mhz)
		SYS_CLK_ON_OFF(0);//0为开系统时钟，1为关系统时钟 
}
 

/**
* @fn void Pow_Delay(uint t)
* @brief 上电延时函数
* @param t	
* @retval 无
*/

#if(POW_UP_DELAY == 1)
#pragma message "编译，void Pow_Up_Delay(uint ms)函数"
void Pow_Up_Delay(uint ms)//1--1ms@12MHz;10-10.05ms@12MHz;100-100ms@12MHz;1000-1000ms
{  
	uint a = 954,b = ms;
	#if(SWITCH_TRACEMODE == 0)	
	#pragma message "工作模式，开启上电延时"
	for (b = ms; b > 0; b--)
	{
		for (a = 954; a > 0; a--)
		{
			WDT_CTRL = 0x07;
		} 
	}	
	#endif
}
#endif

/**
* @fn void Delay_Ms(uint t)
* @brief ms延时函数
* @param t：	延时的毫秒数
* @retval 无
*/

#if ((DELAY_MS_EN == 1))

#pragma message "编译，void Delay_Ms(uint ms)函数"
void Delay_Ms(unsigned int ms)//1--1ms@12MHz;10-10.05ms@12MHz;100-100ms@12MHz;1000-1000ms
{  
	uint a = 954,b = ms;
	for (b = ms; b > 0; b--)
	{
		for (a = 954; a > 0; a--)
		{
			WDT_CTRL = 0x07;
		} 
	}	
}
#endif


/**
* @fn void WDT_Init(void)
* @brief 看门狗初始化
* @param 无
* @retval 无
*/
void WDT_Init(void)
{
	#if CHIP_BF7615CMXX_XXXX

		EA = 0;//关总中断；
		WDT_IP_CLR;//设置WDT中断优级为低，根据实际应运设置优先级
		WDT_INT_FLAG_CLR;//清除看门狗中断标志
		WDT_ON_OFF(0);//仅等于0x55时关闭看门狗
		WDT_CTRL = 7;//设置WDT溢出时间(0~15--18ms~2.304S)7--2.304S
		WDT_IE_SET;	//开WDT中断使能
		EA = 1;//开总中断	

	#endif
}



/**
* @fn void Init_IO(void)
* @brief IO口初始化,将没有用到的或悬空的IO口，设置为IO输出为低
* @param 无
* @retval 无
*/
void Init_IO(void)
{
	#if (TRACEMODE == FALSE) 

		#if CHIP_BF7615CMXX_XXXX
		//IO口初化
		#endif

	#endif

	#if (TRACEMODE == TRUE) 
//		SET_PB3_IO_OUT;
//		SET_PB3_H;
	#endif
}

/**
* @fn void Default_Set_IO(void)
* @brief 默认IO口设置
* @param 无
* @retval 无
*/
void Default_Set_IO(void)
{   
	#if CHIP_BF7615CMXX_XXXX
		//设置为输出；
		//设置为上拉不使能;
		//默认PC2/PC3/PE2/PE3口开漏不使能；
		//设置为输出低
		EA = 0;
	
		REG_ADDR = 0x17;
		REG_DATA = 0x00;//PA0_PU_OFF~PA3_PU_OFF
		DATAA = 0x00;
		TRISA = 0x00;
	
		REG_ADDR = 0x18;
		REG_DATA = 0x00;//PB0_PU~PB7_PU
		DATAB = 0x00;  //PB驱动LED灯拉高，防止偷亮
		TRISB = 0x00;
	
		REG_ADDR = 0x19;
		REG_DATA = 0x00;//PC0_PU~PC7_PU
		DATAC = 0x0F;
		TRISC = 0x00;
		
		REG_ADDR = 0x1B;
		REG_DATA = 0x00;//PE0_PU~PE7_PU
		DATAE = 0xf7;
		TRISE = 0x00;
		
		REG_ADDR = 0x1C;
		REG_DATA = 0x00;//PF4_PU~PF7_PU
		DATAF = 0x00;
		TRISF = 0x00;
		
		REG_ADDR = 0x1D;
		REG_DATA = 0x00;//PG0_PU~PG7_PU
		DATAG = 0x0f;
		TRISG = 0x00;

		REG_ADDR = 0x1E;
		REG_DATA = 0x00;//PH0_PU~PH7_PU
		DATAH = 0x03;
		TRISH = 0x00;
		
		EA = 1;
			
	#endif
}

/**
* @fn void Function_Init(void)
* @brief 功能模块初始化
* @param 无
* @retval 无
*/
void Function_Init(void)
{
	
		#ifdef TRACEMODE
			#if (TRACEMODE == TRUE)
			 //调试模式初始化
				#if CH_MAX
					BF7615CMXX_XXXX_Trace_Mode_Init(0x54,1);
				#endif
			#endif
		#endif
	
		#ifdef UART0_EN
			#if(UART0_EN == 1)
				UART0_Init();//UART0_初始化
			#endif
		#endif
		
		#ifdef UART1_EN
			#if(UART1_EN == 1)
				UART1_Init();//UART1_初始化
			#endif
		#endif
		
		#ifdef UART2_EN
			#if(UART2_EN == 1)	
				UART2_Init();//UART2_初始化
			#endif
		#endif
		
		#ifdef ADC_IS_OPEN
			#if ADC_IS_OPEN
				ADC_Init();//ADC初始化
			#endif
		#endif
		
		#ifdef IDLE_MODE
			#if IDLE_MODE
				Idle_Wake_Up_Init(3000,7);//需要设置dle_IO_Init()及Idle_IORecovrey()函数，配合timer0进行定时使用。
			#endif
		#endif
		
		#ifdef PWM0_EN
			#if PWM0_EN
				PWM0_Set(0,PWM0_FRE,0,PWM0_PORT);//PWM0初始化
			#endif
		#endif
		
		#ifdef PWM1_EN
			#if PWM1_EN
				PWM1_Set(0,PWM1_FRE,0,PWM1_PORT);//PWM1初始化
			#endif
		#endif
		
		#ifdef PWM2_EN
			#if PWM2_EN
				PWM2_Set(0,PWM2_FRE,0);//PWM2初始化
			#endif
		#endif
			
			
		#ifdef PWM3_EN
			#if PWM3_EN
				PWM3_Set(0,PWM3_FRE,0);//PWM3初始化
			#endif
		#endif
	
		#ifdef TIMER0_EN
			#if TIMER0_EN
				Timer0_Init(1000);//定时器0初始化
			#endif
		#endif

		#ifdef TIMER1_EN
			#if ((TIMER1_EN == 1))
				Timer1_Init(185);//定时器1初始化
			#endif
		#endif
		
		#ifdef TIMER2_EN
			#if TIMER2_EN
				Timer2_Init(1,0);//定时器2初始化
			#endif
		#endif
		
		#ifdef TIMER3_EN
			#if TIMER3_EN
				Timer3_Init(1000,0);//定时器3初始化
			#endif
		#endif
	
	#ifdef ExtInt0_EN
		#if ExtInt0_EN
			ExtInt0_Init(2,0x001);//外部中断0初始化
		#endif
	#endif	
	
	#ifdef ExtInt1_EN
		#if ExtInt1_EN
			ExtInt1_Init(0);//外部中断1初始化
		#endif
	#endif
	
	#ifdef ExtInt2_EN
		#if ExtInt2_EN
			ExtInt2_Init(0);//外部中断2初始化
		#endif
	#endif	
	
	#ifdef ExtInt3_EN
		#if ExtInt3_EN
			ExtInt3_Init(0);//外部中断3初始化
		#endif
	#endif	
	
	#ifdef ExtInt4_EN
		#if ExtInt4_EN
			ExtInt4_Init(0,0x000200);//0xFFFFFF//外部中断4初始化
		#endif
	#endif

		#ifdef IICS_EN
			#if ((IICS_EN == 1) && (TRACEMODE == FALSE))
				IIC_Slave_Init(0XC0,1);//IIC从机初始化,0-为选择PC2/3为串口，1选择PE2/3为串口	   
			#endif
		#endif

		
		#ifdef VolDet_EN
			#if	VolDet_EN
				LVDT_Init();//升压/降压检测初始化
			#endif
		#endif
		
		#ifdef LED_SWITCH_EN
			#if	LED_SWITCH_EN
				#if (LED_SER_ARR_EN == 1)
					LED_SER_Init();//LED串行点阵扫描初始化
				#else
					LED_ARR_Init();//LED行列点阵扫描初始化
				#endif
			#endif
		#endif
		
		#ifdef LCD_EN
			#if	LCD_EN
					LCD_Init(1);//LCD初始化,0为内部RC32K,1为外部晶振32768Hz/4MHz，2/3内部RC1MHz
			#endif
		#endif
		
		#ifdef EEPROM_EN
			#if (EEPROM_EN == 1)
				Eeprom_Init();//EEP初始化
			#endif
		#endif
		
		#ifdef SPI_EN
			#if (SPI_EN == 1)
				SPI_Init();//SPI初始化
			#endif
		#endif
		
		#ifdef SNS_NUM
			#if SNS_NUM
			//CTK初始化	
				CTK_Init();
			#endif
		#endif
}

/**
* @fn void MCU_Init(void)
* @brief MUC初始化
* @param 无
* @retval 无
*/
void MCU_Init(void)
{	 
	//BOR初始化
	Bor_Init();
	
	//看门狗初始化
	WDT_Init();

	//配置核工作时钟
	Set_Sys_Clk();

	//配置字对比判断
	CFG_Check();

	//IO口默认设置
	Default_Set_IO();

	//IO口初始化
	Init_IO();

	//功能函数初始化
	Function_Init(); 
	/*用户初始化代码*/
  Led_io_init();
	H_L_PresureSW_IO_init();	
  UART0_Init();
	UART1_Init();
	UART2_Init();
	bump_io_init();
	FLOW_IO_init();	
	ADC_Init();
	PWM2_Init();
  Eeprom_Init();
 /*用户初始化代码*/
  pwdy_time_fun(400);
}
