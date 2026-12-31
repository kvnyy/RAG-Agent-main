/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2020
File name	: drv_adc.c
Author	 	: 
Version	 	: V0.1
Created Date	：2023/03/20
Function 	: ADC初始化
Description	: 
***************************************************************************/

/*include---------------------------------------------------*/
#include "..\MCU_DRV\inc\drv_adc.h"
#include "MCU_Init.h"
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/
/*ADC的普通IO口*/
#define ADC_CFG_PH_PIN  (P_TDSIN_VCC_BIT)
#define ADC_CFG_PC_PIN  (P_TDSOUT_VCC_BIT|P_TDSOUT_GND_BIT)
#define ADC_CFG_PF_PIN  (P_TDSIN_GND_BIT)
#define ADC_CFG_PE_PIN  (P_WATER_VCC_BIT)
/*Private Variable------------------------------------------*/


/*Function declare------------------------------------------*/
void ADC_cfg(void);
void ADC_gpio(void);
/*Function--------------------------------------------------*/
/*----------Start of program code----------*/
//==============================================================================//
/*
*@Function	: ADC_Init
*@Description	: adc相关的初始化动作
*@param in	: none
*@param		: none
*@return	: none
*/
//==============================================================================//
void ADC_Init(void)
{
	ADC_cfg();
	ADC_gpio();
}

//==============================================================================//
/*
*@Function	: ADC_cfg
*@Description	: adc的初始化，包括IO口的初始化
*@param in	: none
*@param		: none
*@return	: none
*/
//==============================================================================//
void ADC_cfg(void)
{
			EA = 0;//关总中断；
			ADC_IP_SET;//设置ADC中断优级为高，根据实际应运设置优先级
			ADC_INT_FLAG_CLR;//清除ADC中断标志位

			ADC_IO_CGF0(ADC_SEL00);//ADC0~ADC06与IO功能选择，对应的位为1为ADC功能，0为IO功能		
			ADC_IO_CGF1(ADC_SEL01);//ADC7~ADC14与IO功能选择，对应的位为1为ADC功能，0为IO功能		
			ADC_IO_CGF2(ADC_SEL02);//ADC15~ADC22与IO功能选择，对应的位为1为ADC功能，0为IO功能		
			ADC_IO_CGF3(ADC_SEL03);//ADC23~ADC30与IO功能选择，对应的位为1为ADC功能，0为IO功能		
			ADC_IO_CGF4(ADC_SEL04);//ADC31~ADC38与IO功能选择，对应的位为1为ADC功能，0为IO功能		
			ADC_IO_CGF5(ADC_SEL05);//ADC39~ADC43与IO功能选择，对应的位为1为ADC功能，0为IO功能		
		
			ADC_SAMP_SET(ADC_SAMPT);			//ADC采样时间配置选择，   	bit[7:0],(0~255)采样时间为(ADC_SPT+1)*4*T_adc_clk
			ADC_FLTER_SET(ADC_FLTER);			//ADC滤波选择，bit[7],(0~1),0:不加RC滤波；1：加RC滤波；//20-07-20
			ADC_CALW_SET(ADC_CALW); 			//采样延时时间选择, bit[5:4](0~3)：0:0(ADC_CLK),1:2(ADC_CLK),1:4(ADC_CLK),2:8(ADC_CLK)
			ADC_CKV_SET(ADC_CKV);					//模拟输入信号时钟分频选择，bit[3:2],(0~3)-(12MhHz,8MHz,4MHz,2MHz)
			ADC_ADCK_SET(ADC_ADCK);				//ADC分频选择，							bit[1:0],(0~3)-(8MHz,6MhHz,4MHz,3MHz)
			ADC_OFFSETI_SET(ADC_OFFSETI);	//ADC偏置电流大小选择，			bit[1:0],(0~3)(4uA,4uA,5uA,5uA)
			ADC_WNUM_SET(ADC_WAIT);				//转换完毕距离转换时间选择，bit[6:2],(0~31)(X+3)*T_adc_clk,需要(X+3)*T_adc_clk > 4*ADC_ANCK
			ADC_PD(0);//开启ADC模块
			ADC_CTRL(2);//ADC比较器失调消除：2为时序2,5为时序3,建议为2
			ADC_SAMBG_SET(ADC_SAMBG);//采样时序与比较时序间隔选择，bit[6],(0~1),0:间隔0(ADC_CLK)；1：间隔1(ADC_CLK);
			ADC_VIN_SEL(ADC_VIN);//ADC内部通道输入电压选择：00：1.362V;01:2.253V;10:3.111V;11:4.082V;
			ADC_VREF_SEL(ADC_VREF);//参考源电压选择：0：VCC;1:ADC_VREF
			ADC_VREF_VOL_SEL(ADC_VREF_VOL);//参考电压选择ADC_VREF：0：2V;1:4V(ADC_ADCK须为3MHz)

      ADC_SCAN_CLR;//关闭ADC扫描
			ADC_IE_CLR;//关闭ADC中断使能
			EA = 1;//开总中断
}
//==============================================================================//
/*
*@Function	: ADC_gpio
*@Description	: adc相关的普通IO口配置
*@param in	: none
*@param		: none
*@return	: none
*/
//==============================================================================//
void ADC_gpio(void)
{
	DATAC &= ~ADC_CFG_PC_PIN;	//PA.预赋值.0xff
	TRISC &= ~ADC_CFG_PC_PIN;	//GPIO->out (0-out,1-in)
	
	DATAE &= ~ADC_CFG_PE_PIN;	//PA.预赋值.0xff
	TRISE &= ~ADC_CFG_PE_PIN;	//GPIO->out (0-out,1-in)

	DATAF &= ~ADC_CFG_PF_PIN;	//PA.预赋值.0xff
	TRISF &= ~ADC_CFG_PF_PIN;	//GPIO->out (0-out,1-in)	
	
	DATAH &= ~ADC_CFG_PH_PIN;	//PH.预赋值.0xff
	TRISH &= ~ADC_CFG_PH_PIN;	//GPIO->out (0-out,1-in)	
}

