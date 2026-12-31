#ifndef __BF7612CMXX_API_ADC_H__
#define __BF7612CMXX_API_ADC_H__

/******************************************ADC参数配置************************************/
#define ADC_NUM 0//ADC26_VIN固定开启,所以ADC_NUM>=2，ADC_NUM<=26，ADC_NUM = ADC_IN + N*ADCXX。
/*********ADC开启关闭 OPEN-CLOSE********/
#define ADC_00 CLOSE
#define ADC_01 CLOSE
#define ADC_02 CLOSE
#define ADC_03 CLOSE
#define ADC_04 CLOSE
#define ADC_05 CLOSE
#define ADC_06 CLOSE
#define ADC_07 CLOSE

#define ADC_08 CLOSE
#define ADC_09 CLOSE
#define ADC_10 CLOSE
#define ADC_11 CLOSE
#define ADC_12 CLOSE
#define ADC_13 CLOSE
#define ADC_14 CLOSE
#define ADC_15 CLOSE

#define ADC_16 CLOSE
#define ADC_17 CLOSE
#define ADC_18 CLOSE
#define ADC_19 CLOSE
#define ADC_20 CLOSE
#define ADC_21 CLOSE
#define ADC_22 CLOSE
#define ADC_23 CLOSE

#define ADC_24 CLOSE
#define ADC_25 CLOSE

#if ADC_NUM
#define ADC_IN OPEN//ADC26_VIN固定开启,所以ADC_NUM>=2，ADC_NUM<=26，ADC_NUM = ADC_IN + N*ADCXX。
#else
#define ADC_IN CLOSE
#endif


#define	ADC_MODE				  1		//ADC获取数据模式						1:查询模式，0:中断模式
#define ADC_SAMPT					5	//ADC采样时间配置选择，   		bit[7:0],(0~255)采样时间为(ADC_SPT+1)*4*T_adc_clk
#define ADC_WNUM					31	//转换完毕距离转换时间选择，	bit[7:3],(X+3)*T_adc_clk,需要(X+3)*T_adc_clk > 4*T_ADC_ANCK 
#define ADC_SAMBG					1		//采样时序与比较时序间隔选择，0为间隔0，1为间隔1(ADC_CLK)
#define ADC_SAMDEL				3		//采样延时选择，0为间隔0(ADC_CLK)，1为2(ADC_CLK)，2为4(ADC_CLK)，3为8(ADC_CLK)
#define ADC_FILTER				1		//输入信号滤波选择，0为不加RC滤波，1为加RC滤波
#define ADC26_VIN					1		//ADC26内部输入电压选择，1为2.253V，其它：保留。Vin = (ADC_Data/ADC26_Data)*V_ADC26,其中V_ADC26需要从芯片读校准电压值
#define ADC_OFFSETI				3		//ADC偏置电源大小选择，ADC_OFFSETI[1:0]；ADC_OFFSETI[0]比较器偏置电流大小:0为4uA，1为5uA；ADC_OFFSETI[1]运放偏置电流大小:0为4uA，1为5uA；

#define ADC_CTRL					0		//ADC比较器失调消除选择，0/1为先采样再失调消除，2为所有开关一起断开，3为开关依次断开，默认为2

#define ADC_ANCK					3		//模拟输入信号时钟分频选择，	bit[3:2],(0~3)-(12MHz,8MhHz,4MHz,2MHz)
#define ADC_DCLK					2		//ADC分频选择，							bit[1:0],(0~3)-(8MHz,6MhHz,4MHz,3MHz)


#define GET_VOL_AVG_NUM 	16	//获取电压求平均次数
/******************************************ADC参数配置************************************/


#define ADC_IE_SET IEN1 |= 0x10																	//开ADC中断使能
#define ADC_IE_CLR IEN1 &= ~0x10																//关ADC中断使能
#define ADC_IP_SET IPL1 |= 0x10																	//设置ADC中断优先级为高
#define ADC_IP_CLR IPL1 &= ~0x10																//设置ADC中断优先级为低
#define ADC_INT_FLAG_CLR IRCON1 &= ~0x10												// 清除ADC中断标志位


#define ADC_IO_CGF(x)	 		{ADC_IO_SEL1 |= (uchar)(x);ADC_IO_SEL2 |= (uchar)(x>>8);ADC_IO_SEL3 |= (uchar)(x>>16);ADC_IO_SEL4 |= (uchar)(x>>24);}	//对应的位为1选择为ADC功能																		//ADC与IO功能选择，对应的位为1为ADC功能，0为IO功能
#define ADC_SAMP_SET(x) 	ADC_SPT = x																					//ADC采样时间配置选择，     bit[7:0]，(0~255)采样时间为(ADC_SPT+1)*4*T_adc_clk
#define ADC_WNUM_SET(x) 	{ADC_CFG1 &= ~(0xF8);ADC_CFG1 |= (0xF8&(x<<3));}		//转换完毕距离转换时间选择，bit[7:3],(X+3)*T_adc_clk,需要(X+3)*T_adc_clk > 4*T_ADC_ANCK 
#define ADC_SAMPBG_SET(x) {ADC_CFG1 &= ~(0x04);ADC_CFG1 |= (0x04&(x<<2));}		//采样时序与比较时序间隔选择，0为间隔0，1为间隔1(ADC_CLK)
#define ADC_SAMPDEL_SET(x){ADC_CFG1 &= ~(0x03);ADC_CFG1 |= (0x03&(x<<0));}		//采样延时选择，0为间隔0(ADC_CLK)，1为2(ADC_CLK)，2为4(ADC_CLK)，3为8(ADC_CLK)
#define ADC_FILTER_SET(x) {ADC_CFG2 &= ~(0x40);ADC_CFG2 |= (0x40&(x<<6));}		//输入信号滤波选择，0为不加RC滤波，1为加RC滤波
#define ADC26_VIN_SET(x)   {ADC_CFG2 &= ~(0x30);ADC_CFG2 |= (0x30&(x<<4));}		//ADC26内部输入电压选择，1为2.253V，其它：保留
#define ADC_I_SET(x)   		{ADC_CFG2 &= ~(0x0C);ADC_CFG2 |= (0x0C&(x<<2));}		//ADC偏置电源大小选择，ADC_OFFSETI[1:0]；ADC_OFFSETI[0]比较器偏置电流大小:0为4uA，1为5uA；ADC_OFFSETI[1]运放偏置电流大小:0为4uA，1为5uA；
#define ADC_CTRL_SET(x)   {ADC_CFG2 &= ~(0x03);ADC_CFG2 |= (0x03&(x<<0));}		//ADC比较器失调消除选择，ADC比较器失调消除选择，0/1为先采样再失调消除，2为所有开关一起断开，3为开关依次断开，默认为2

#define ADC_ANCK_SET(x) {ADCCKC &= ~(0x0C);ADCCKC |= (0x0C&(x<<2));}					//模拟输入信号时钟分频选择，bit[3:2],(0~3)-(12MHz,8MhHz,4MHz,2MHz)
#define ADC_DCLK_SET(x) 	{ADCCKC &= ~(0x03);ADCCKC |= (0x03&(x<<0));}				//ADC分频选择，				bit[1:0],(0~3)-(8MHz,6MhHz,4MHz,3MHz)
#define ADC_PD(x) 			{PD_ANA &= ~(0x01);PD_ANA |= (0x01&(x<<0));}					//ADC模块开启0为开启，1为关闭


#define ADC_ADDR_SET(x)	 {ADC_SCAN_CFG &= ~(0x3E);ADC_SCAN_CFG |= (0x3E&(x<<1));}//ADC通道地址选择，			bit[5:1],(0~25)-(ADC0~ADC25)
#define ADC_SCAN_EN	 	 	 {ADC_SCAN_CFG &= ~0x01;ADC_SCAN_CFG |= 0x01;}					//ADC模块开启从低0到1
#define ADC_SCAN_CLR	 	  ADC_SCAN_CFG &= ~0x01																	//ADC扫描关闭，				bit[0],0为关闭，硬件清零

#define ADC_IS_OPEN ((ADC_00 == TRUE) || (ADC_01 == TRUE) || (ADC_02 == TRUE) || (ADC_03 == TRUE) || (ADC_04 == TRUE)  || (ADC_05 == TRUE) || (ADC_06 == TRUE) || \
										 (ADC_07 == TRUE) || (ADC_08 == TRUE) || (ADC_09 == TRUE) || (ADC_10 == TRUE) || (ADC_11 == TRUE)  || (ADC_12 == TRUE) || (ADC_13 == TRUE) || \
										 (ADC_14 == TRUE) || (ADC_15 == TRUE) || (ADC_16 == TRUE) || (ADC_17 == TRUE) || (ADC_18 == TRUE)  || (ADC_19 == TRUE) || (ADC_20 == TRUE) || \
										 (ADC_21 == TRUE) || (ADC_22 == TRUE) || (ADC_23 == TRUE) || (ADC_24 == TRUE) || (ADC_25 == TRUE)  || (ADC_IN == TRUE))

#define OPENADC (((ulong)ADC_00)<<0	|((ulong)ADC_01)<<1	|((ulong)ADC_02)<<2	|((ulong)ADC_03)<<3	|((ulong)ADC_04)<<4	|\
								 ((ulong)ADC_05)<<5 |((ulong)ADC_06)<<6 |((ulong)ADC_07)<<7 |((ulong)ADC_08)<<8 |((ulong)ADC_09)<<9 |\
								 ((ulong)ADC_10)<<10|((ulong)ADC_11)<<11|((ulong)ADC_12)<<12|((ulong)ADC_13)<<13|((ulong)ADC_14)<<14|\
								 ((ulong)ADC_15)<<15|((ulong)ADC_16)<<16|((ulong)ADC_17)<<17|((ulong)ADC_18)<<18|((ulong)ADC_19)<<19|\
								 ((ulong)ADC_20)<<20|((ulong)ADC_21)<<21|((ulong)ADC_22)<<22|((ulong)ADC_23)<<23|((ulong)ADC_24)<<24|((ulong)ADC_25)<<25|((ulong)ADC_IN)<<26)
				 
#define OPENADC_NUM (ADC_00 + ADC_01 + ADC_02 + ADC_03 + ADC_04 + ADC_05 + ADC_06 + ADC_07 + ADC_08 + ADC_09 + ADC_10 \
									 + ADC_11 + ADC_12 + ADC_13 + ADC_14 + ADC_15 + ADC_16 + ADC_17 + ADC_18 + ADC_19 + ADC_20 + ADC_21 \
									 + ADC_22 + ADC_23 + ADC_24 + ADC_25 + ADC_IN)  

#if ADC_IS_OPEN
	extern uint xdata adc_data[];
	extern void ADC_Init(void);

	extern uint Adc26;
	extern uint Adc26_count;
	extern ulong Adc26_AVG;
	
	extern uint Adc_ch;
	extern uint Adc_ch_count;
	extern ulong Adc_ch_AVG;
	extern uint vol;
	extern uint Get_VOL(uchar adc_ch_num);


	#if (ADC_MODE == 1)	
	extern uint Get_ADC(uchar adc_ch);
	#endif
	
	extern bit adc_scan_done;
	
#endif

#if ADC_IS_OPEN
	#if ADC_MODE
	extern bit ADC_Start_Flag;
	extern uint  ADC_Rest_Max_Count;
	extern uint  ADC_Start_Count;
	extern void  ADC_Reset_Count(void);
	extern void ADC_Delay_us(unsigned int us);
	#endif
#endif

#endif