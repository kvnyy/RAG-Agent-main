#include ".\CTK_Library\Config.h"

#if (PWM0_EN == 1)
	#pragma message "编译，void PWM0_Init(void)函数"
	
	//函数名：PWM0_Init(void)
	//功  能：初始化PWM0
	//参  数：无
	//返回值：无

	void PWM0_Init(void)
	{ 
		#if (PWM0_CH_EN & 0x01)
			SET_PB0_IO_OUT;
		#endif
		
		#if (PWM0_CH_EN & 0x02)
			SET_PB1_IO_OUT;
		#endif
		
		#if (PWM0_CH_EN & 0x04)
			SET_PB2_IO_OUT;
		#endif
		
		#if (PWM0_CH_EN & 0x08)
			SET_PB3_IO_OUT;
		#endif
	
		
		PWM0_CH_CTRL |= PWM0_CH_EN;
		PWM0_CH_CTRL |= (PWM0_POLO_SEL<<4);
		PWM_EN |= (PWM0_DUTY_MODE<<3);
		PWM_EN |= 0x01;
		PWM0_CH0_CNT_L = 0x00;
		PWM0_CH0_CNT_H = 0x00;
		PWM0_CH1_CNT_L = 0x00;
		PWM0_CH1_CNT_H = 0x00;
		PWM0_CH2_CNT_L = 0x00;
		PWM0_CH2_CNT_H = 0x00;
		PWM0_CH3_CNT_L = 0x00;
		PWM0_CH3_CNT_H = 0x00;
		PWM0_MOD_L = 0x00;
		PWM0_MOD_H = 0x00;
	}
	
	//函数名：void PWM0A_Set(uint pwm0a_fre, uint pwm0a_rank)
	//功  能：设置PWM0A
	//参  数：pwm0a_fre频率，
	//参  数：pwm0a_rank占空比,pwm0a_cnt =(24.0*1000000)/(pwm0a_fre*1000.0),pwm0a_rank 应<= pwm0a_cnt();
	//[pwm0a_fre,pwm0a_rank]-[4000,6000]--4KHz 100%duty,[pwm0a_fre,pwm0a_rank]-[2000,12000]--4KHz 100%duty
	//返回值：无
	#if (PWM0_CH_EN & 0x01)
	void PWM0A_Set(uint pwm0a_fre, uint pwm0a_rank)
	{ 
			uint pwm0a_cnt = 0;
		
			pwm0a_cnt = (24.0*1000000)/(pwm0a_fre*1.0)-1;
			if(pwm0a_rank <= pwm0a_cnt)
			{
					PWM0_CH0_CNT_L = (uchar)pwm0a_rank;
					PWM0_CH0_CNT_H = (uchar)(pwm0a_rank>>8);
			}
			else
			{
					PWM0_CH0_CNT_L = 0xFF;
					PWM0_CH0_CNT_H = 0xFF;
			}
			PWM0_MOD_L = (uchar)pwm0a_cnt;
			PWM0_MOD_H = (uchar)(pwm0a_cnt>>8);
			
			
	} 
	#endif
	
	//函数名：void PWM0B_Set(uint pwm0b_fre, uint pwm0b_rank)
	//功  能：设置PWM0B
	//参  数：pwm0b_fre频率，
	//参  数：pwm0b_rank占空比,pwm0b_cnt =(24.0*1000000)/(pwm0b_fre*1000.0),pwm0b_rank 应<= pwm0b_cnt();
	//[pwm0b_fre,pwm0b_rank]-[4000,6000]--4KHz 100%duty,[pwm0b_fre,pwm0b_rank]-[2000,12000]--4KHz 100%duty
	//返回值：无
	#if (PWM0_CH_EN & 0x02)
	void PWM0B_Set(uint pwm0b_fre, uint pwm0b_rank)
	{ 
			uint pwm0b_cnt = 0;
		
			pwm0b_cnt = (24.0*1000000)/(pwm0b_fre*1.0)-1;
			if(pwm0b_rank <= pwm0b_cnt)
			{
					PWM0_CH1_CNT_L = (uchar)pwm0b_rank;
					PWM0_CH1_CNT_H = (uchar)(pwm0b_rank>>8);
			}
			else
			{
					PWM0_CH1_CNT_L = 0xFF;
					PWM0_CH1_CNT_H = 0xFF;
			}
			PWM0_MOD_L = (uchar)pwm0b_cnt;
			PWM0_MOD_H = (uchar)(pwm0b_cnt>>8);
			
	} 
	#endif
	
	//函数名：void PWM0C_Set(uint pwm0c_fre, uint pwm0c_rank)
	//功  能：设置PWM0C
	//参  数：pwm0c_fre频率，
	//参  数：pwm0c_rank占空比,pwm0c_cnt =(24.0*1000000)/(pwm0c_fre*1000.0),pwm0c_rank 应<= pwm0c_cnt();
	//[pwm0c_fre,pwm0c_rank]-[4000,6000]--4KHz 100%duty,[pwm0c_fre,pwm0c_rank]-[2000,12000]--4KHz 100%duty
	//返回值：无
	#if (PWM0_CH_EN & 0x04)
	void PWM0C_Set(uint pwm0c_fre, uint pwm0c_rank)
	{ 
			uint pwm0c_cnt = 0;

			pwm0c_cnt = (24.0*1000000)/(pwm0c_fre*1.0)-1;
			if(pwm0c_rank <= pwm0c_cnt)
			{
					PWM0_CH2_CNT_L = (uchar)pwm0c_rank;
					PWM0_CH2_CNT_H = (uchar)(pwm0c_rank>>8);
			}
			else
			{
					PWM0_CH2_CNT_L = 0xFF;
					PWM0_CH2_CNT_H = 0xFF;
			}
			PWM0_MOD_L = (uchar)pwm0c_cnt;
			PWM0_MOD_H = (uchar)(pwm0c_cnt>>8);
			
	} 
	#endif
	//函数名：void PWM0D_Set(uint pwm0d_fre, uint pwm0d_rank)
	//功  能：设置PWM0D
	//参  数：pwm0d_fre频率，
	//参  数：pwm0d_rank占空比,pwm0d_cnt =(24.0*1000000)/(pwm0d_fre*1000.0),pwm0d_rank 应<= pwm0d_cnt();
	//[pwm0d_fre,pwm0d_rank]-[4000,6000]--4KHz 100%duty,[pwm0d_fre,pwm0d_rank]-[2000,12000]--4KHz 100%duty
	//返回值：无
	#if (PWM0_CH_EN & 0x08)
	void PWM0D_Set(uint pwm0d_fre, uint pwm0d_rank)
	{ 
			uint pwm0d_cnt = 0;
	
			pwm0d_cnt = (24.0*1000000)/(pwm0d_fre*1.0)-1;
			if(pwm0d_rank <= pwm0d_cnt)
			{
					PWM0_CH3_CNT_L = (uchar)pwm0d_rank;
					PWM0_CH3_CNT_H = (uchar)(pwm0d_rank>>8);
			}
			else
			{
					PWM0_CH3_CNT_L = 0xFF;
					PWM0_CH3_CNT_H = 0xFF;
			}
			PWM0_MOD_L = (uchar)pwm0d_cnt;
			PWM0_MOD_H = (uchar)(pwm0d_cnt>>8);
		
	} 
	#endif
#endif
	
#if (PWM1_EN == 1)
	#pragma message "编译，void PWM1_Init(void)函数"
	
	//函数名：PWM1_Init(void)
	//功  能：初始化PWM1
	//参  数：无
	//返回值：无

	void PWM1_Init(void)
	{ 
		SET_PD0_IO_OUT;
		PWM_EN |= 0x02;
		PWM1_L_L = 0x00;
		PWM1_L_H = 0x00;
		PWM1_H_L = 0x00;
		PWM1_H_H = 0x00;
	}
	
	
	#pragma message "编译void PWM1_Set(bit pwm1_switch,ulong pwm1_fre,ulong pwm1_duty)函数"
	//函数名：void PWM1_Set(bit pwm1_switch,ulong pwm1_fre,ulong pwm1_duty);
	//功  能：PWM1配置
	//参  数：bit pwm1_switch:PWM1功能模块开关控制，0为关，1为开；ulong pwm1_fre频率(Hz);ulong pwm1_duty:PWM高电平级数 (0 <= pwm1_duty <= pwm1_h_l);
	//返回值：无
	//[pwm1_fre,pwm1_duty]-[4000-6000]-[4K,100%];[pwm1_fre,pwm1_duty]-[2000-12000]-[2K,100%];
	void PWM1_Set(bit pwm1_switch,ulong pwm1_fre,ulong pwm1_duty)
	{	
		uint xdata pwm1_h = 0X00;
		uint xdata pwm1_l = 0X00;	
		ulong xdata pwm1_h_l = ((24.0*1000000*1.0) / (pwm1_fre*1.0));
		if(pwm1_switch == 1)
		{
			SET_PD0_IO_OUT;
			PWM_EN |= 0x02;
			if(pwm1_duty <= pwm1_h_l)
			{
				pwm1_h = pwm1_duty;
				pwm1_l = pwm1_h_l - (ulong)pwm1_h;
			}
			else
			{
				pwm1_h = (uint)pwm1_h_l;
				pwm1_l = 0;
			}
			PWM1_L_L = (uchar)(pwm1_l);
			PWM1_L_H = (uchar)(pwm1_l >> 8);
			PWM1_H_L = (uchar)(pwm1_h);
			PWM1_H_H = (uchar)(pwm1_h >> 8);
		}
		else
		{
				PWM1_L_L = 0x00;
				PWM1_L_H = 0x00;
				PWM1_H_L = 0x00;
				PWM1_H_H = 0x00;
				PWM_EN &= ~0x02;
				SET_PD0_IO_IN;
		}	
	}  
	#endif
	
	#if (PWM2_EN == 1)
	#pragma message "编译，void PWM2_Init(void)函数"
	
	//函数名：PWM2_Init(void)
	//功  能：初始化PWM2
	//参  数：无
	//返回值：无

	void PWM2_Init(void)
	{ 
		SET_PD1_IO_OUT;
		PWM_EN |= 0x04;
		PWM2_L_L = 0x00;
		PWM2_L_H = 0x00;
		PWM2_H_L = 0x00;
		PWM2_H_H = 0x00;
	}
	
	
	#pragma message "编译void PWM2_Set(bit pwm2_switch,ulong pwm2_fre,ulong pwm2_duty)函数"
	//函数名：void PWM2_Set(bit pwm2_switch,ulong pwm2_fre,ulong pwm2_duty)
	//功  能：PWM2配置
	//参  数：bit pwm2_switch:PWM2功能模块开关控制，0为关，1为开；ulong pwm2_fre频率(Hz);ulong pwm2_duty:PWM高电平级数 (0 <= pwm2_duty <= pwm2_h_l);
	//返回值：无
	//[pwm1_fre,pwm1_duty]-[4000-6000]-[4K,100%];[pwm1_fre,pwm1_duty]-[2000-12000]-[2K,100%];
	void PWM2_Set(bit pwm2_switch,ulong pwm2_fre,ulong pwm2_duty)
	{	
		uint xdata pwm2_h = 0X00;
		uint xdata pwm2_l = 0X00;	
		ulong xdata pwm2_h_l = ((24.0*1000000*1.0) / (pwm2_fre*1.0));
		if(pwm2_switch == 1)
		{
			SET_PD1_IO_OUT;
			PWM_EN |= 0x04;
			if(pwm2_duty <= pwm2_h_l)
			{
				pwm2_h = pwm2_duty;
				pwm2_l = pwm2_h_l - (ulong)pwm2_h;
			}
			else
			{
				pwm2_h = (uint)pwm2_h_l;
				pwm2_l = 0;
			}
			PWM2_L_L = (uchar)(pwm2_l);
			PWM2_L_H = (uchar)(pwm2_l >> 8);
			PWM2_H_L = (uchar)(pwm2_h);
			PWM2_H_H = (uchar)(pwm2_h >> 8);
		}
		else
		{
				PWM2_L_L = 0x00;
				PWM2_L_H = 0x00;
				PWM2_H_L = 0x00;
				PWM2_H_H = 0x00;
				PWM_EN &= ~0x04;
				SET_PD1_IO_IN;
		}	
	}  
	#endif
	