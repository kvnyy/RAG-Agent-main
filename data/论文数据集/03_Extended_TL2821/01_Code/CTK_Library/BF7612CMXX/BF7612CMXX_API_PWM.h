#ifndef __BF7612CMXX_API_PWM_H__
#define __BF7612CMXX_API_PWM_H__

#define PWM0_EN					1	//PWM0使能配置,1:使能编译，0:不使能编译,PWM 周期 = ({PWM0_MOD_H,PWM0_MOD_L+1}/24)us,PWM高电平级数{1~((24000000/(PWM0_Fre)-1)}，频率范围：推荐370Hz~369KHz
#define PWM0_CH_EN 			0x01//bit[3:0]-PWM0D_CH3/PWM0C_CH2/PWM0B_CH1/PWM0A_CH0，对应的位为1时选择该通道，为0时不选择该通道
#define PWM0_DUTY_MODE 	0x00//bit[2:0]-PWM0D_CH3/PWM0C_CH2/PWM0B_CH1，对应的位为1时选择CH0占空比，为0时选择自身通道占空比
#define PWM0_POLO_SEL 	0x00//bit[3:0]-PWM0D_CH3/PWM0C_CH2/PWM0B_CH1/PWM0A_CH0，对应的位为1时计数器溢出使能输出低，为0时计数器溢出使能输出高

#define PWM1_EN					0	//PWM1使能配置，		 	 				1:使能编译，0:不使能编译
#define PWM2_EN					0	//PWM2使能配置，		 	 				1:使能编译，0:不使能编译

#if (PWM0_EN == 1)
	extern 	void PWM0_Init(void);

	#if (PWM0_CH_EN & 0x01)
	extern void PWM0A_Set(uint pwm0a_fre, uint pwm0a_rank);
	#endif

	#if (PWM0_CH_EN & 0x02)
	extern void PWM0B_Set(uint pwm0b_fre, uint pwm0b_rank);
	#endif

	#if (PWM0_CH_EN & 0x04)
	extern void PWM0C_Set(uint pwm0c_fre, uint pwm0c_rank);
	#endif

	#if (PWM0_CH_EN & 0x08)
	extern void PWM0D_Set(uint pwm0d_fre, uint pwm0d_rank);
	#endif
#endif



#if (PWM1_EN == 1)
extern void PWM1_Init(void);
extern void PWM1_Set(bit pwm1_switch,ulong pwm1_fre,ulong pwm1_duty);
#endif

#if (PWM2_EN == 1)
extern void PWM2_Init(void);
extern void PWM2_Set(bit pwm2_switch,ulong pwm2_fre,ulong pwm2_duty);
#endif
#endif