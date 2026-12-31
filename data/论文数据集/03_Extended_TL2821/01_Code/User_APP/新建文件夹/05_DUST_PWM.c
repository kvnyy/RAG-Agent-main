//*********************************************************************************************************************************************	
// FileName  : .c
// Project   : 
// Author    : Chen Jia Sheng
//*********************************************************************************************************************************************	
#include "User_HAL/User_HAL_H/00_User_HAL.h"
#include "User_APP/User_APP_H/00_User_APP.h"
//*********************************************************************************************************************************************	
#if DUST_EN	

#define Dust_LEN		30

//*********************************************************************************************************************************************	
xdata unsigned int  PM2D5Valve =0;			//PM2.5数据
xdata unsigned int  PM2D5Valve3 = 0;		//PM2.5数据3  客户实际测试发现此传感器不准，需要除以2才会接近实际值；故此数据还要再次处理
xdata unsigned int  Dust1msCount = 0;
xdata unsigned int  Dust1SCount;
xdata unsigned char DustVCC_Count;
//xdata unsigned char DustVCC_Count1;
//xdata unsigned int  DustValve[Dust_LEN];
//xdata unsigned int  DustValve_Sort[Dust_LEN];
xdata unsigned int  Dust_30_Valve[30];
xdata unsigned char Dust30_Count;
xdata unsigned int  PM2D5Valve_NEW;
xdata unsigned int  PARU1;				//PM2.5的1级指数门槛值
xdata unsigned int  PARU2;				//PM2.5的2级指数门槛值
xdata unsigned int  PARU3;				//PM2.5的3级指数门槛值

////*********************************************************************************************************************************************	
bit F_PWM_LOW;
bit F_DustERR;									//粉尘传感器异常旗标
bit F_Display_PM;								//PM数据有效后才开始显示
bit F_PM_OK;

bit F_Dust_WaiBu;

//*********************************************************************************************************************************************	
//因PWM在中断里处理，所以电源要在主程序里处理，放1秒旗标下
//*********************************************************************************************************************************************	
void Dust_PWM_Mode()
{
	unsigned int y,Sort_Temp;
//DEBUG 
//	F_POWERON = 1;
	if(F_POWERON)
	{
		IO_DustVCC =DustON;					//开粉尘传感器电源
//*********************************************************************************************************************************************	
//异常处理
		if(Dust1msCount>999)
		{ 
				Dust1msCount = 999;
		}

		Dust1SCount++;
		if(Dust1SCount>=60)
		{ //粉尘传感器出故障，如果是正常此寄存器会一直清0
				Dust1SCount = 60;
				F_DustERR =1;
		}
		else
		{
				F_DustERR =0;
		}
//*********************************************************************************************************************************************
//显示处理
//前30秒显示  ---		
//	if(F_POWERON)
//	{
	#if	Dust_Select == Dust_PM1003		
		DustVCC_Count++;
		if(DustVCC_Count>=30)	
		{
			DustVCC_Count = 30;
			if(!F_Display_PM)
			{ //解决动画效果的旗标	
				F_Display_PM = 1;			
			}
		}
	#elif	Dust_Select == Dust_PM2005
		
		if(F_PM_OK)
		{ //解决动画效果的旗标	
			F_Display_PM = 1;			
		}			
		
	#endif
		
//	}

		if(PM2D5Valve3>999)
		{
			PM2D5Valve3 =999;
		}


		Dust_30_Valve[Dust30_Count] = PM2D5Valve3;
		
		Dust30_Count++;
		if(Dust30_Count>=30)
		{
			Dust30_Count = 0;
		}

		if(F_Display_PM)
		{ //开机30秒后才有PM2.5的值
			
		#if	Dust_Select == Dust_PM1003			
			Sort_Temp = 0;
			for(y=0;y<30;y++)
			{
				Sort_Temp += Dust_30_Valve[y];
				
			}
			PM2D5Valve_NEW = Sort_Temp/30;

		#elif	Dust_Select == Dust_PM2005		
			
			PM2D5Valve_NEW = PM2D5Valve3;
		#endif
			
			if(PM2D5Valve_NEW>500)
			{
				PM2D5Valve_NEW = 500;
				
			}

			if(!F_Dust_WaiBu)
			{
				PM2D5Valve = PM2D5Valve_NEW;
			}
//			for(y=0;y<Dust_LEN;y++)
//			{
//				for(x=0;x<Dust_LEN-y;x++)
//				{
//					if(DustValve_Sort[x] < DustValve_Sort[x+1])
//					{
//						Sort_Temp = DustValve_Sort[x];
//						DustValve_Sort[x]   = DustValve_Sort[x+1];
//						DustValve_Sort[x+1] = Sort_Temp;
//					}		
//				}					
//			}

		}

	}
	else
	{
		Dust30_Count = 0;
		Dust1msCount = 0;
	}
}


//*********************************************************************************************************************************************	
//放1ms中断里: 能不在中断处理的就不要在中断处理
//*********************************************************************************************************************************************	
void Get_Dust_PWM()
{
	if(IO_DustVCC == DustON)
	{
		if(!IO_DustPWM)
		{
			F_PWM_LOW =1;
			Dust1msCount++;
//只要工作	正常过，有电平就正常。哪怕持续低（如果一开始就持续低则要报异常）			
			if(F_PM_OK) 
			{
				Dust1SCount = 0;
			}
		}
		else
		{ //高电平
			if(F_PWM_LOW)
			{ 
				F_PWM_LOW = 0;
//*********************************************************************************************************************************************	
				PM2D5Valve3 = Dust1msCount;
				F_PM_OK = 1;

				Dust1msCount = 0;
			}
		}						
	}

}


#endif


