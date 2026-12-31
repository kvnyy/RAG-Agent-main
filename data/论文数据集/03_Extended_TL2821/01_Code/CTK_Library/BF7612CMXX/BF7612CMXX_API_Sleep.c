#include ".\CTK_Library\Config.h"

#if SLEEP_MODE
	bit Sleep_Flag = 1;
	uint xdata Sleep_Count = 0;
	void Sleep(void);
#endif

#if SLEEP_MODE
	
	//-----------------------------------------------------------------//
	//函数名称： Sleep_IO_Recovrey()
	//函数功能： Sleep_IO_Recovrey模式还原IO口状态
	//输入参数： 无
	//输出参数： 无
	//返 回 值： 无
	//-----------------------------------------------------------------//
	void Sleep_IO_Recovrey()
	{
	//根据应用还原IO口状态	
	}

	//-----------------------------------------------------------------//
	//函数名称： Sleep_IO_Set()
	//函数功能： Sleep模式IO设置,建议将未用到的IO口设置为输出为低
	//输入参数： 无
	//输出参数： 无
	//返 回 值： 无
	//-----------------------------------------------------------------//
	void Sleep_IO_Set()
	{
	//根据应用初始化IO	
//		SNS_IO_SEL1 = 0x00;//bit0~bit7-0：设置为IO口；1：设置为SNS；
//		SNS_IO_SEL2 = 0x00;//bit0~bit7-0：设置为IO口；1：设置为SNS；
//		SNS_IO_SEL3 = 0x00;//bit0~bit2-0：设置为IO口；1：设置为SNS；
//		SNS_IO_SEL3 = 0x00;//bit0~bit2-0：设置为IO口；1：设置为SNS；

//		ODRAIN_EN = ~0x03;  //0: 设置为PA口漏不使能；1：设置为PA口漏使能；
//		PU_PA = ~0x03;
//		PU_PB = ~0xFF;		//0：设置为上拉不使能；1：设置为上拉使能；
//		PU_PC = ~0xFF;		//0：设置为上拉不使能；1：设置为上拉使能；
//		PU_PD = ~0xFF;		//0：设置为上拉不使能；1：设置为上拉使能；

//		TRISA = 0x00;
//		TRISB = 0x00;
//		TRISC = 0x00;
//		TRISD = 0x00;	   //0：设置为输出；1：设置为输入；

//		DATAA = 0x00;
//		DATAB = 0x00;
//		DATAC = 0x00;
//		DATAD = 0x00;	  //0：设置为输出低；1：设置为输出高；
	}

		//-----------------------------------------------------------------//
	//函数名称： void Sleep()
	//函数功能： 深度休眠模式
	//输入参数： 无
	//输出参数： 无
	//返 回 值： 无
	//-----------------------------------------------------------------//
	void Sleep(void)
	{
		
		if(Sleep_Flag == 1)
		{						
				WDT_IE_CLR;//关看门狗中断
				LVDT_IE_CLR;//关低压中断
				CTK_IE_CLR;//关CTK中断
				ADC_IE_CLR;//关ADC中断
				LED_IE_CLR;//关LED中断
			
				IIC_IE_CLR;//关IIC中断
				UART0_IE_CLR;//关串口中断
			
				T2_IE_CLR;//关定时器2中断
				T1_IE_CLR;//关定时器1中断
				T0_IE_CLR;//关定时器0中断
				
				
				INT2_IE_CLR;//关外部中断2
				INT1_IE_CLR;//关外部中断1
				INT0_IE_SET;//开外部中断0
				
				WDT_ON_OFF(0x55);//关看门狗，仅等于0x55时关闭看门狗
				Sleep_IO_Set();//进入Sleep前IO设置，根据应用需求设置
				Delay_Ms(1);
				BOR_OFF;//关掉电复位功能
				
				PCON = 0x01;//进入省电模式等待唤醒
				
				BOR_ON;//开掉电复位功能
				WDT_ON_OFF(0);//开看门狗，仅等于0x55时关闭看门狗
				Sleep_IO_Recovrey();//退出省电模式后IO状态设置，根据应用需求设置


			//唤醒后中断恢复，根据应用需求设置
//				WDT_IE_CLR;//关看门狗中断
//				LVDT_IE_CLR;//关低压中断
				CTK_IE_SET;//开CTK中断
//				ADC_IE_CLR;//关ADC中断
//				LED_IE_CLR;//关LED中断
			
//				IIC_IE_CLR;//关IIC中断
//				UART0_IE_CLR;//关串口中断
//				UART1_IE_CLR;//关串口中断
//			
//				T2_IE_CLR;//关定时器2中断
//				T1_IE_CLR;//关定时器1中断
				T0_IE_SET;//开定时器0中断
							
//				INT2_IE_CLR;//关外部中断2
//				INT1_IE_CLR;//关外部中断1
//				INT0_IE_SET;//开外部中断0

				Sleep_IO_Recovrey();//恢复中断使能设置，根据应用需求设置
		}
		else
		{
			
		}
				
	}
#endif
