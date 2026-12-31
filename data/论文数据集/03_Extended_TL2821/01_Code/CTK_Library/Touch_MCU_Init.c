#include ".\CTK_Library\Config.h"

#if SNS_NUM

//-----------------------------------------------------------------//
//函数名称： void CTK_Init(void)
//函数功能： CTK初始化
//输入参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//

void CTK_Init(void)
{
	EA = 0;											//关总中断
	//设置CTK扫描参数及基线更新参数
	CTK_Set_Para();
	
	CTK_IE_SET;
	CTK_IP_CLR;
	
	TRISB |= ((open_sns >> 0)  & 0xFF);
	TRISC |= ((open_sns >> 8)  & 0xFF);
	TRISD |= ((open_sns >> 16) & 0xFF);
	TRISA |= ((open_sns >> 24) & 0x03);
	
	SNS_IO_SEL1 |= ((open_sns)&0xFF);
	SNS_IO_SEL2 |= ((open_sns>>8)&0xFF);
	SNS_IO_SEL3 |= ((open_sns>>16)&0xFF);
	SNS_IO_SEL4 |= ((open_sns>>24)&0x03);//SNS、IO选择

	
	CTK_PRS_SW_SET(0);					//前端充放电开关,1为关，0为开
	CTK_RESO_SET(CTK_RESO);   	//0~7 CTK电容扫描分辨率，计数器位数：(CFG_CTK_RESOLUTION+9)位。
	CTK_PRS_SET(CTK_PRS); 			//PRS(充放电频率) = 48/2/(x+4)；x = 56时，PRS(充放电频率) = 400K；x = 62(正态)或63(均匀)，PRS(充放电频率) = (1~1.5~3)MHz。
	CTK_DS_SET(CTK_DS); 				//检测速度0:24MHz,1:12MHz,2:6MHz,3:4MHz
	CTK_PAR_SET(Mode); 					//0为单通道模式，1为多通道并联模式
	CTK_RB_SET(CTK_RB);					//选择RB电阻大小0:10K,1:20K,2:30K,3:40K,4:60K,5:80K,6:150K,7:300K。
	CTK_VTH_SET(CTK_REF);				//参考电压(0:1.5V),(1:2.1V),(2:2.5V),(3:2.8V),(4:3.2V),(5:3.5V),(6:3.8V),(7:4.2V);注：VCC-VTH>0.5V
	CTK_PULL_I_SET(pull_i_value[0]);//设置电流源级数
	CTK_PRE_CH_SET(1);					//预充电时间：0为20us,1为40us
	CTK_PRE_DISCH_SET(1);				//预放电时间：0为2us,1为10us
	CTK_PD_SET(0);							//0为CTK开，1为CTK关
	CTK_STOP;										//停止扫描


	CTK_ADDR_SET(sensor_open[0]);
	CTK_START;
	EA = 1;											//开总中断
	
}
#endif

//-----------------------------------------------------------------//
//函数名称： void Init_IO(void)
//函数功能： IO口初始化,将没有用到的或悬空的IO口，设置为IO输出为低
//输入参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//
void Init_IO(void)
{
	#if (TRACEMODE == FALSE) 
		//IO口初化
		//例:SET_PB0_IO_OUT;
		//例:SET_PB0_H;

	#endif

	#if (TRACEMODE == TRUE) 
//		SET_PB3_IO_OUT;
//		SET_PB3_H;
	#endif
}

//-----------------------------------------------------------------//
//函数名称： void Default_Set_IO(void)
//函数功能： 默认IO口设置
//输入参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//
void Default_Set_IO(void)
{   

		SNS_IO_SEL1 = 0x00;//bit0~bit7-0：设置为IO口；1：设置为SNS；
		SNS_IO_SEL2 = 0x00;//bit0~bit7-0：设置为IO口；1：设置为SNS；
		SNS_IO_SEL3 = 0x00;//bit0~bit7-0：设置为IO口；1：设置为SNS；
		SNS_IO_SEL4 = 0x00;//bit0~bit1-0：设置为IO口；1：设置为SNS；
	
		ODRAIN_EN = ~0x03;//0: 设置为PA口漏不使能；1：设置为PA口漏使能；
		IICCON &= ~0x01;//IIC工作关使能
		PU_PA = ~0x03;
		PU_PB = ~0xFD;		//0：设置为上拉不使能；1：设置为上拉使能；
		PU_PC = ~0xFF;		//0：设置为上拉不使能；1：设置为上拉使能；
		PU_PD = ~0xFF;		//0：设置为上拉不使能；1：设置为上拉使能；

		DATAA = 0x00;
		DATAB = 0x02;
		DATAC = 0x00;
		DATAD = 0x00;	  //0：设置为输出低；1：设置为输出高；
	
		TRISA = 0x00;
		TRISB = 0x02;
		TRISC = 0x00;
		TRISD = 0x00;	   //0：设置为输出；1：设置为输入；

}



//-----------------------------------------------------------------//
//函数名称： void Trace_Mode_Init(void)
//函数功能： 调试模式初始化
//输入参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//

void Trace_Mode_Init(void)
{
	#if (TRACEMODE == TRUE)

	
			BF7612CMXX_Trace_Mode_Init();


	#endif

}



//-----------------------------------------------------------------//
//函数名称： void Function_Init(void)
//函数功能： 功能模块初始化
//输入参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//
void Function_Init(void)
{
	

#if (TRACEMODE == TRUE)

	#if Timer0_EN

		Timer0_Init(1000);//定时器0初始化

	#endif
	
	#if Timer1_EN

		Timer1_Init(1000);//定时器1初始化

	#endif
	
	#if Timer2_EN
	
		Timer2_Init(1);//定时器2初始化

	#endif
	
	#if IDLE_MODE
		Idle_Wake_Up_Init(5000,3);//Idle初始化
	#endif 
	
	#if(UART0_EN == 1)
		UART0_Init();//UART0_初始化
	#endif
	
	#if(UART1_EN == 1)
		UART1_Init();//UART1_初始化
	#endif
	
	#if (PWM0_EN == 1)
		PWM0_Init();
		
		#if (PWM0_CH_EN & 0x01)
			PWM0A_Set(4000,3000);
		#endif
		
		#if (PWM0_CH_EN & 0x02)
			PWM0B_Set(4000,3000);
		#endif
		
		#if (PWM0_CH_EN & 0x04)
			PWM0C_Set(4000,3000);
		#endif
		
		#if (PWM0_CH_EN & 0x08)
			PWM0D_Set(4000,3000);
		#endif

	#endif
	
	#if (PWM1_EN == 1)
		PWM1_Init();
		PWM1_Set(1,4000,3000);
	#endif
	
	#if (PWM2_EN == 1)
		PWM2_Init();
		PWM2_Set(1,4000,3000);
	#endif
	
	#if (LED_EN == 1)
		LED_SER_Init();
	#endif
	
	#if ExtInt0_EN
		ExtInt0_Init(2);
	#endif
	
	#if ExtInt1_EN
		ExtInt1_Init(2);
	#endif
	
	#if ExtInt2_EN
		ExtInt2_Init(0);
	#endif
	
	#if ((VolDet_EN == 1))
		LVDT_Init();
	#endif
	
	#if ADC_IS_OPEN
		ADC_Init();
	#endif
	
	#if EEPROM_EN
		Eeprom_Init();
	#endif
		
	#if SNS_NUM
		//CTK初始化	
		CTK_Init();
	#endif
	
	
#endif


#if (TRACEMODE == FALSE)
	
	#if Timer0_EN

		Timer0_Init(1000);//定时器0初始化

	#endif
	
	#if Timer1_EN

		Timer1_Init(125);//定时器1初始化

	#endif
	
	#if Timer2_EN
	
		Timer2_Init(1);//定时器2初始化

	#endif
	
	#if IDLE_MODE
		Idle_Wake_Up_Init(5000,3);//Idle初始化
	#endif 
	
	#if(UART0_EN == 1)
		UART0_Init();//UART0_初始化
	#endif
	
	#if(UART1_EN == 1)
		UART1_Init();//UART1_初始化
	#endif
	
	#if (PWM0_EN == 1)
		PWM0_Init();
		
		#if (PWM0_CH_EN & 0x01)
			PWM0A_Set(4000,0);
		#endif
		
		#if (PWM0_CH_EN & 0x02)
			PWM0B_Set(4000,3000);
		#endif
		
		#if (PWM0_CH_EN & 0x04)
			PWM0C_Set(4000,3000);
		#endif
		
		#if (PWM0_CH_EN & 0x08)
			PWM0D_Set(4000,3000);
		#endif


	#endif
	
	#if (PWM1_EN == 1)
		PWM1_Init();
		PWM1_Set(1,4000,3000);
	#endif
	
	#if (PWM2_EN == 1)
		PWM2_Init();
		PWM2_Set(1,4000,3000);
	#endif
	
	#if (LED_EN == 1)
		LED_SER_Init();
	#endif
	
	#if ExtInt0_EN
		ExtInt0_Init(2);
	#endif
	
	#if ExtInt1_EN
		ExtInt1_Init(2);
	#endif
	
	#if ExtInt2_EN
		ExtInt2_Init(0);
	#endif
	
	#if ((VolDet_EN == 1))
		LVDT_Init();
	#endif
	
	#if ADC_IS_OPEN
		ADC_Init();
	#endif
	
	#if EEPROM_EN
		Eeprom_Init();
	#endif
	
	#if IICS_EN
		IIC_Slave_Init(0xC0);
	#endif
	
	#if SNS_NUM
		//CTK初始化	
		CTK_Init();
	#endif
		 

#endif
}

//-----------------------------------------------------------------//
//函数名称： void MCU_Init(void)
//函数功能:		MUC初始化
//输入参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//
void MCU_Init(void)
{	 
	
	#if	BOR_EN
		#pragma message "开启掉电复位"
		BOR_ON;//开启掉电复位
	#endif
	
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

	//调试模式初始化
	Trace_Mode_Init();

	//功能函数初始化
	Function_Init(); 
	

}