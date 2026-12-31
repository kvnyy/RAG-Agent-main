#include ".\CTK_Library\Config.h"
#include "User_APP/User_APP_H/00_User_APP.h"


uchar Time_1S_cnt;
uchar Time_10MS_cnt;

#if Timer0_EN
uchar TH0_Reload = 0;
uchar TL0_Reload = 0;

#if SNS_NUM
uint xdata ctk_soft_reset_max_count = 30000;
#endif

uint xdata sclen_soft_reset_count = 0;
uint xdata sclen_soft_reset_max_count = 0;

void Reset_Cnt_Add(void);
void Set_SCLEN(void);


#endif 

#if Timer1_EN
	uchar TH1_Reload = 0;
	uchar TL1_Reload = 0;
#endif


//-----------------------------------------------------------------//
//函数名称： void Timer0_Init(uint Timer0Us)
//函数功能： 定时器0初始化
//输入参数： uint Timer0Us:定时Timer0Us us时间，Timer0Us取值范围1~10000 
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//
#if Timer0_EN

	#pragma message "编译，void Timer0_Init(uint Timer0Us)函数"
	void Timer0_Init(uint Timer0Us)
	{
		EA = 0;//关总中断；
	
		T0_IP_SET;//根据实际应运设置优先级
		T0_INT_FLAG_CLR;//清除Timer0中断标志
		T0_CT_MODE(0); //Timer0定时/计数模式选择0为定时模式，1为计数模式
		T0_MODE_SET(1); //Timer0定时模式选择：0：13bit定时或计数模式，1：16bit定时，2：8bit重载定时或计数模式，3：8bit定时或计数和8bit定时模式 tiemr0_clk=(1/12)*sys_clk
		
		TH0 = (65536 - ((uint)((Timer0Us*1.0)*((SYSCLK*1.0)/12.0))))>>8;
		TL0 = (65536 - ((uint)((Timer0Us*1.0)*((SYSCLK*1.0)/12.0))));
	
		
		TH0_Reload = TH0;
		TL0_Reload = TL0;
		
		#if SNS_NUM
			ctk_soft_reset_max_count = (500000 / Timer0Us);//计算定时500ms的次数
		#endif
		
		#if IICS_EN
			sclen_soft_reset_max_count = (500000 / Timer0Us);//计算定时500ms的次数
		#endif

		#if IDLE_MODE
			Idle_Time_Count =  (1000 / Timer0Us);//计算定时1ms的次数
		#endif
		
		#if ADC_IS_OPEN
				#if ADC_MODE
				ADC_Rest_Max_Count = (100000 / Timer0Us);//计算定时100ms的次数
				#endif
		#endif

		
		T0_IE_SET;//使能Timer0中断 
		T0_RUN;//开启Timer0
		EA = 1;//开总中断	  
	}
//-----------------------------------------------------------------//
//函数名称： void Timer0_ISR() interrupt 1
//函数功能： 定时器0中断子函数
//输入参数： 无
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//
void Timer0_ISR() interrupt 1
{
	TH0 = TH0_Reload;   
	TL0 = TL0_Reload;
	T0_INT_FLAG_CLR;//清除Timer0中断标志
//*************************************************************************************************************************** 
	LED_Disp();
	UR0TimeMS++;
	TimeBase_ms_CallBack();
	
//*************************************************************************************************************************** 	
	Time_10MS_cnt++;
	if(Time_10MS_cnt>9)
	{
		Time_10MS_cnt = 0;
		F_TIME_10MS = 1;
		
		Time_1S_cnt++;
		if(Time_1S_cnt>99)
		{
			Time_1S_cnt = 0;
			F_1Second = 1;
			
		}
	}
	
//*************************************************************************************************************************** 
	if(Time_10MS_cnt & 0x01)				//2ms为一周期，步进马达为500HZ
  {
		if(!F_ChipSunTest)
		{
     Step1Motor();
		}
	}	
	
//*************************************************************************************************************************** 	
	#if SNS_NUM
		Reset_Cnt_Add();
		if(keys_flag != 0)
		{
			long_key_clear_count++;	
		}
		else
		{
			long_key_clear_count = 0;
		}
	#endif
	
	#if IICS_EN
		Set_SCLEN();
	#endif
		
	#if ADC_IS_OPEN
		#if ADC_MODE
			ADC_Reset_Count();
		#endif
	#endif
	
	#if IDLE_MODE
		if(keys_flag == 0)
		{
			
			if(Idle_Flag == 0)
			{
				Idle_Time_Count1++;
				if(Idle_Time_Count1 >= Idle_Time_Count)
				{
					Idle_Time_Count1 = 0;
					Idle_Wait_Count++;
					if(Idle_Wait_Count > (Step_In_Idle_Time-50))
					{
							parallel_mode = 1;
							
					}
					if(Idle_Wait_Count > Step_In_Idle_Time)
					{
						
						Idle_Wait_Count = 0;
						
						Idle_Flag = 1;
																										
					}
				}
			}
			else
			{
					
			}
		}
		else
		{
				Idle_Flag = 0;
		}
	
	#endif

	#if(VolDet_EN == 1)

	if(Low_Volotage_Flag == 1)
	{
		if(Low_Volotage_Flag_Count < 10000)
		{
			Low_Volotage_Flag_Count++;
			if(Low_Volotage_Flag_Count > 10)
			{
				Low_Volotage_Flag = 0;
				Low_Volotage_Flag_First = 1;	
				Low_Volotage_Flag_Count = 0;
			}
		}	
	}

	#endif
}
#endif

//-----------------------------------------------------------------//
//函数名称： void Timer1_Init(uint Timer1Us)
//函数功能： 定时器0初始化
//输入参数： uint Timer1Us:定时Timer1Us us时间，Timer1Us取值范围1~10000 
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//
#if ((Timer1_EN == 1))
#pragma message "编译，void Timer1_Init(uint Timer1Us)函数"
void Timer1_Init(uint Timer1Us)
{
	EA = 0;//关总中断；
	T1_IP_SET;//根据实际应运设置优先级
	T1_INT_FLAG_CLR;//清除Timer1中断标志
	T1_CT_MODE(0); //Timer1定时/计数模式选择0为定时模式，1为计数模式 
	T1_MODE_SET(1); //设置为16位计算器，tiemr1_clk=(1/12)*sys_clk

	
	TH1 = (65536 - ((uint)((Timer1Us*1.0)*((SYSCLK*1.0)/12.0))))>>8;
	TL1 = (65536 - ((uint)((Timer1Us*1.0)*((SYSCLK*1.0)/12.0))));
		
	TH1_Reload = TH1;
	TL1_Reload = TL1;

	T1_IE_SET;//开Timer1中断使能 
	T1_RUN;//开启Timer1
	EA = 1;//开总中断	  
}
//-----------------------------------------------------------------//
//函数名称： void Timer1_ISR() interrupt 3
//函数功能： 定时器1中断子函数
//输入参数： 无
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//
void Timer1_ISR() interrupt 3
{		
	TH1 = TH1_Reload;   
	TL1 = TL1_Reload; 
	T1_INT_FLAG_CLR;//清除Timer1中断标志
//*************************************************************************************************************************** 		
	Motor_FG();
	CLK_PWM_HZ();
	
//*************************************************************************************************************************** 
} 
#endif



//-----------------------------------------------------------------//
//函数名称： void Timer2_Init(unsigned int Timer2Ms)
//函数功能： 定时器2初始化
//输入参数： unsigned int Timer2Ms:定时ims时间，i取值范围1~1999
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//
#if Timer2_EN

	#pragma message "编译，void Timer2_Init(uint Timer2Ms)函数"
	void Timer2_Init(unsigned int Timer2Ms)
	{
		unsigned int data dat;
				
		EA = 0;//关总中断；
		
		T2_IP_SET;//根据实际应运设置优先级
		T2_INT_FLAG_CLR;//清除Timer2中断标志
		T2_STOP;//bit0为0时停止计时，bit0为1时开启计时
		dat = (Timer2Ms * 32.768)-1;//内部RC32.7KHz
		
		
		TIMER2_SET_H = dat/256;
		TIMER2_SET_L = dat%256;
		
		T2_MODE_SET(1);//bit1为0时手动重载模式，bit[1] 1为时自动重载模式  	
		T2_CNT_MODE_SET(0);//Timer2计数步进模式选择：0：1个时钟计数步进，1：65536个时钟计数步进
		
		#if (TIMER2_CLK_SEL == 0)//0为内部RC32K

			T2_XTAL_SET(1);//Timer2 外部晶振开关,1为关，0为开
			T2_CLK_SET(0);//Timer2定时时钟选择：0：内部RC32.7KHz，1：外部晶振
		
		#elif (TIMER2_CLK_SEL == 1)//1为外部晶振32768Hz
			TRISD |= 0x0C;
			REG_ADDR = 0x1F;
			REG_DATA = 0x00;
			REG_ADDR = 0x00;
			T2_XTAL_SET(0);//Timer2 外部晶振开关,1为关，0为开
			T2_CLK_SET(1);//Timer2定时时钟选择：0：内部RC32.7KHz，1：外部晶振
			
		#elif (TIMER2_CLK_SEL == 2)//2为外部晶振4MHz
			TRISD |= 0x0C;
			REG_ADDR = 0x1F;
			REG_DATA = 0x01;
			REG_ADDR = 0x00;
			T2_XTAL_SET(0);//Timer2 外部晶振开关,1为关，0为开
			T2_CLK_SET(1);//Timer2定时时钟选择：0：内部RC32.7KHz，1：外部晶振
			
		#else
		
		#endif
		
		T2_IE_SET;//开启Timer2中断使能
		T2_RUN;//开启Timer2
		EA = 1;//开总中断	
	
	}
#endif
//-----------------------------------------------------------------//
//函数名称： void Timer2_WDT_ISR() interrupt 14
//函数功能： Timer2_WDT_ISR断子函数
//输入参数： 无
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//
void Timer2_WDT_ISR() interrupt 14
{
	if(INT_PE_STAT & 0x02)
	{
			WDT_INT_FLAG_CLR;//清除看门狗中断标志	
	}
	if(INT_PE_STAT & 0x01)
	{
			T2_INT_FLAG_CLR;//清除Timer2中断标志位
	}

}


//-----------------------------------------------------------------//
//函数名称： void Reset_Cnt_Add()
//函数功能： CTK/IIC/外部中断出错计数器累加函数
//输入参数： 无
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//
	#if Timer0_EN
	#if SNS_NUM
	void Reset_Cnt_Add()
	{
			ctk_soft_reset_count++;
			if(ctk_soft_reset_count >= ctk_soft_reset_max_count)
			{
				ctk_soft_reset_count = 0;
				SOFT_RST = 0x55;
			}
	}
	#endif
	#endif

//-----------------------------------------------------------------//
//函数名称： void Set_SCLEN(void)
//函数功能： 计数判断恢复SCLEN，定时器0开启有效，建议定时时间设置为1Ms
//输入参数： 无
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//
#if Timer0_EN
#if IICS_EN
void Set_SCLEN(void)
{
	#if IICS_EN
		if(SCLEN == 0)
		{
			sclen_soft_reset_count++;//SCLEN未释放计数
			if(sclen_soft_reset_count >= sclen_soft_reset_max_count)
			{
				SCLEN_SET;
				sclen_soft_reset_count = 0;							
			}					
		}
		else
		{
			sclen_soft_reset_count = 0;	
		}
		
	#endif
}
#endif
#endif

