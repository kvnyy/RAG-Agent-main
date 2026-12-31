#include ".\CTK_Library\Config.h"
//-----------------------------------------------------------------//
//函数名称： void CFG_Check(void)
//函数功能： 配置字对比判断(对应MCU04芯片)
//输入参数： 无
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//
uchar CFG_Rb_Rate = 100;		 
void CFG_Check(void)
{   
	unsigned char i = 0;
	unsigned int	code add_cfg[21] = {0x81FF,0x43FF,0x43FD,0x43FB,0x43F9,0x43F7,0x43F5,0x43F3,0x43F1,0x43EF,0x43ED,0x43EB,0x43E9,0x43E7,0x43E5,0x43E3,0x43E1,0x43DF,0x43DD,0x43DB,0x43D9};
	unsigned char code add_cfg_Bit[21] = {0x1E,0x01,0x1F,0x3F,0xFF,0x3F,0xFF,0x3F,0xFF,0x7F,0x0F,0x03,0x07,0x03,0xFF,0xFF,0xFF,0x03,0xFF,0xFF,0xFF};

	for(i = 0; i < 21;i++)
	{
		REG_ADDR = i;
		if((CBYTE[add_cfg[i]]&add_cfg_Bit[i]) != (REG_DATA&add_cfg_Bit[i]))
		{
			SOFT_RST = 0x55;
		}	
	}
	if((CBYTE[0x43CD] >= 64)&&(CBYTE[0x43CD] <= 96))
	{
		CFG_Rb_Rate = ((ulong)(CBYTE[0x43CD]*100)/80);
	}
}
//-----------------------------------------------------------------//
//函数名称： void Delay_Us(uint us)
//函数功能： 延时为几us
//输入参数： us
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//
#if (DELAY_US_EN == 1)
#pragma message "编译，void Delay_Us(uint us)函数"  
void Delay_Us(uint us)//1--2.38us@12MHz;10-11.8us@12MHz;100-106us@12MHz;1000-1.045ms
{
	for (; us > 0; us--)
	{	
		WDT_CTRL = 0x07;
	}		
}
 
#endif
//-----------------------------------------------------------------//
//函数名称： void Set_Sys_Clk(void)
//函数功能： 系统时钟设置
//输入参数： 无 
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//
void Set_Sys_Clk(void) 
{
	SYS_CLK_SET(SYSCLK_SEL);//系统时钟选择0-12MHz,1-6MHZ,2-4MHz
}
 

//-----------------------------------------------------------------//
//函数名称： void Pow_Delay(uint t)
//函数功能： 上电延时函数，根据实际应用情况选择调用。
//输入参数： t
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//

#if (POW_UP_DELAY == 1)
#pragma message "编译，void Pow_Up_Delay(uint ms)函数"
void Pow_Up_Delay(uint ms)//参考1--1ms@12MHz;10-10.05ms@12MHz;100-100ms@12MHz;1000-1000ms
{  
	uint a = 954,b = ms;
	#if(SWITCH_TRACEMODE == 0)	
	#pragma message "工作模式，开启上电延时"
//	for (b = ms; b > 0; b--)
//	{
//		for (a = 954; a > 0; a--)
//		{
//			WDT_CTRL = 0x07;
//		} 
//	}	
	#endif
}
#endif

//-----------------------------------------------------------------//
//函数名称： void Delay_Ms(uint t)
//函数功能： ms延时函数
//输入参数： t
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//

#if ((DELAY_MS_EN == 1)||(SLEEP_MODE != 0))
#pragma message "编译，void Delay_Ms(uint ms)函数"
void Delay_Ms(uint ms)//1--1ms@12MHz;10-10.05ms@12MHz;100-100ms@12MHz;1000-1000ms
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


//-----------------------------------------------------------------//
//函数名称： void WDT_Init(void)
//函数功能： 看门狗初始化
//输入参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//
void WDT_Init(void)
{

		EA = 0;//关总中断；
		WDT_IP_CLR;//设置WDT中断优级为低，根据实际应运设置优先级
		WDT_INT_FLAG_CLR;//清除看门狗中断标志
		WDT_ON_OFF(0);//仅等于0x55时关闭看门狗
		WDT_CTRL = 7;//设置WDT溢出时间(0~15--18ms~2.304S)7--2.304S
		WDT_IE_SET;	//开WDT中断使能
		EA = 1;//开总中断	
}
