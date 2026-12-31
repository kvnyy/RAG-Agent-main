//*********************************************************************************************************************************************	
// FileName  : .c
// Project   : 
// Author    : Chen Jia Sheng
//*********************************************************************************************************************************************	
#include "User_HAL/User_HAL_H/00_User_HAL.h"
#include "User_APP/User_APP_H/00_User_APP.h"
//*********************************************************************************************************************************************	
#if DUST_EN	

#define Dust_LEN									30
//*********************************************************************************************************************************************	
xdata unsigned int  PM2D5Valve =0;			//PM2.5数据
xdata unsigned int  PM2D5Valve3 = 0;		//PM2.5数据3  客户实际测试发现此传感器不准，需要除以2才会接近实际值；故此数据还要再次处理
xdata unsigned int  Dust1msCount = 0;
xdata unsigned int  Dust1SCount;
xdata unsigned char DustVCC_Count;
xdata unsigned int  Dust_30_Valve[30];
xdata unsigned char Dust30_Count;
xdata unsigned int  PM2D5Valve_NEW;
//xdata unsigned int  PARU1;				//PM2.5的1级指数门槛值
//xdata unsigned int  PARU2;				//PM2.5的2级指数门槛值
//xdata unsigned int  PARU3;				//PM2.5的3级指数门槛值

xdata unsigned char Dust_100ms;


xdata unsigned char PMLevel;
xdata unsigned char PMLevelOld;
//xdata unsigned char PM2D5_Count;
xdata unsigned char PM2D5_Count1;
xdata unsigned char PM2D5_Count2;
xdata unsigned char PM2D5_Level;


//*********************************************************************************************************************************************	
bit F_PWM_LOW;
bit F_DustERR;									//粉尘传感器异常旗标
bit F_Display_PM;								//PM数据有效后才开始显示
bit F_PM_OK;
bit F_PM25_OK;
bit F_Dust_WaiBu;

bit F_POWERON;
bit F_RGB_ON_20S;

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
		if(F_ChipSunTest)
		{
			return;
		}

		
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
		else if(Dust1SCount>=3)			
		{ //粉尘传感器出故障，如果是正常此寄存器会一直清0
			F_PM25_OK = 0;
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
		if(DustVCC_Count==3)	
		{
			F_RGB_ON = F_RGB_ON_Old;
		}
		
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
			//最近30秒的平均值
			PM2D5Valve_NEW = Sort_Temp/30;

		#elif	Dust_Select == Dust_PM2005		
			
			PM2D5Valve_NEW = PM2D5Valve3;
		#endif
			
			if(PM2D5Valve_NEW>500)
			{
				PM2D5Valve_NEW = 500;
				
			}


			PM2D5Valve = PM2D5Valve_NEW;
			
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
//		IO_DustVCC =DustOFF;					//关粉尘传感器电源
//		F_Display_PM = 0;	
//		F_PM_OK = 0;
//		F_DustERR = 0;
//		DustVCC_Count = 0;
//		F_PWM_LOW = 0;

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
				F_PM_OK = 0;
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
				F_PM25_OK = 1;

				Dust1msCount = 0;
			}
		}						
	}

}


//*********************************************************************************************************************************************
//
//*********************************************************************************************************************************************
void Level_Manage()								//等级管理			
{
//	unsigned char i;
//	unsigned int  j,temp;

#if DUST_EN		
//*********************************************************************************************************************************************
//PM2.5	
	if((F_Display_PM)||(F_Dust_WaiBu))
	{	

		if(PM2D5Valve<=PARU1-CriticalValve)   //15
		{ //1档   
			PM2D5_Level = 1;
			PMLevelOld  = 1;
		
		}
		else if(PM2D5Valve<=PARU1+CriticalValve)	
		{ //缓冲区 维持原状态
			if(PMLevelOld>=2)
			{
				PM2D5_Level = 2;
			
			}
			else
			{
				PM2D5_Level = 1;
			}
		
		}
		else 	if(PM2D5Valve<=PARU2-CriticalValve)
		{ //2档   
			PM2D5_Level = 2;
			PMLevelOld  = 2;
		
		}
		else if(PM2D5Valve<=PARU2+CriticalValve)	
		{ //缓冲区 维持原状态
			if(PMLevelOld>=3)
			{
				PM2D5_Level = 3;
			
			}
			else
			{
				PM2D5_Level = 2;
			}
		}
		else
		{ //3档  
			PM2D5_Level = 3;
			PMLevelOld  = 3;
		
		}		
//		else 	if(PM2D5Valve<=PARU3-CriticalValve)
//		{ //3档  
//			PM2D5_Level = 3;
//			PMLevelOld  = 3;
//		
//		}
//		else if(PM2D5Valve<=PARU3+CriticalValve)	
//		{ //缓冲区 维持原状态
//			if(PMLevelOld>=4)
//			{
//				PM2D5_Level = 4;
//				
//			}
//			else
//			{
//				PM2D5_Level = 3;
//				
//			}
//		}
//		else
//		{ //4档  
//			PM2D5_Level = 4;
//			PMLevelOld  = 4;			
//		}
//**********************************************************************************************		
		if(PMLevel<PM2D5_Level)
		{//当前等级比较低，持续20秒后升级
			PM2D5_Count1 = 0;
			PM2D5_Count2++;
			if(PM2D5_Count2 >=20)
			{
				PM2D5_Count2 = 0;
				PMLevel++;
				PMLevel=PM2D5_Level;
				if((WorkMode!=2)&&(F_Disp_OFF))
				{
					RGB_Data();	
					F_Disp_OFF = 0;
					if(!F_RGB_ON)
					{
						F_RGB_ON_First = 1;
					}
					F_RGB_ON_20S = 1;
					NO_KEY_Count = 0;
				}
				
			}
			
		}
		else if(PMLevel>PM2D5_Level)
		{//污染等级在下降，持续20秒后降级
			PM2D5_Count2 = 0;
			PM2D5_Count1++;
			if(PM2D5_Count1 >=20)
			{
				PM2D5_Count1 = 0;
//				PMLevel--;
				PMLevel=PM2D5_Level;
				if((WorkMode!=2)&&(F_Disp_OFF))
				{
					RGB_Data();	
					F_Disp_OFF = 0;
					if(!F_RGB_ON)
					{
						F_RGB_ON_First = 1;
					}
					F_RGB_ON_20S = 1;
					NO_KEY_Count = 0;
					
				}				
			}
			
		}
		else
		{
			PM2D5_Count1 = 0;
			PM2D5_Count2 = 0;	
		}
		
		
	}
	else
	{
		PMLevelOld = 1;			//用来区分PM2.5缓冲区用
		PM2D5_Level = 1; 
		PMLevel = 1;	

	}
#endif	
}



#endif


