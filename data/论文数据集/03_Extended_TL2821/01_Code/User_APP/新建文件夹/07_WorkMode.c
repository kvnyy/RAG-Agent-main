//*********************************************************************************************************************************************	
// FileName  : .c
// Project   : 
// Author    : Chen Jia Sheng
//*********************************************************************************************************************************************	
#include "User_HAL/User_HAL_H/00_User_HAL.h"
#include "User_APP/User_APP_H/00_User_APP.h"
//*********************************************************************************************************************************************
xdata unsigned char PMLevel;
xdata unsigned char PMLevelOlde;
xdata unsigned char TLevel=0;
xdata unsigned char HumiLevel;
xdata unsigned char PM2D5_Count;
xdata unsigned char PM2D5_Count1;
xdata unsigned char PM2D5_Count2;
xdata unsigned char PM2D5_Level;
xdata unsigned int  PM2D5Valve_OUT;
xdata unsigned int  DustValve_ADV[5];
xdata unsigned char Level_XARU;

	
//*********************************************************************************************************************************************
//
//*********************************************************************************************************************************************
void Level_Manage()								//等级管理			
{
//	unsigned char i;
//	unsigned int  j,temp;
	Level_XARU = 0;

#if DUST_EN		
//*********************************************************************************************************************************************
//PM2.5	
	if((F_Display_PM)||(F_Dust_WaiBu))
	{	

		PM2D5Valve_OUT = PM2D5Valve;

		
		if(PM2D5Valve_OUT<=PARU1-CriticalValve)   //15
		{ //1档   
			PM2D5_Level = 1;
			PMLevelOlde  = 1;
		
		}
		else if(PM2D5Valve_OUT<=PARU1+CriticalValve)	
		{ //缓冲区 维持原状态
			if(PMLevelOlde>=2)
			{
				PM2D5_Level = 2;
			
			}
			else
			{
				PM2D5_Level = 1;
			}
		
		}
		else 	if(PM2D5Valve_OUT<=PARU2-CriticalValve)
		{ //2档   
			PM2D5_Level = 2;
			PMLevelOlde  = 2;
		
		}
		else if(PM2D5Valve_OUT<=PARU2+CriticalValve)	
		{ //缓冲区 维持原状态
			if(PMLevelOlde>=3)
			{
				PM2D5_Level = 3;
			
			}
			else
			{
				PM2D5_Level = 2;
			}
		}
		else 	if(PM2D5Valve_OUT<=PARU3-CriticalValve)
		{ //3档  
			PM2D5_Level = 3;
			PMLevelOlde  = 3;
		
		}
		else if(PM2D5Valve_OUT<=PARU3+CriticalValve)	
		{ //缓冲区 维持原状态
			if(PMLevelOlde>=4)
			{
				PM2D5_Level = 4;
				
			}
			else
			{
				PM2D5_Level = 3;
				
			}
		}
		else
		{ //4档  
			PM2D5_Level = 4;
			PMLevelOlde  = 4;			
		}
//**********************************************************************************************		
		if(PMLevel<PM2D5_Level)
		{//当前等级比较低，持续3秒后升1级
			PM2D5_Count1 = 0;
			PM2D5_Count2++;
			if(PM2D5_Count2 >=3)
			{
				PM2D5_Count2 = 0;
				PMLevel++;
				
			}
			
		}
		else if(PMLevel>PM2D5_Level)
		{//污染等级在下降，持续3秒后降1级
			PM2D5_Count2 = 0;
			PM2D5_Count1++;
			if(PM2D5_Count1 >=3)
			{
				PM2D5_Count1 = 0;
				PMLevel--;
				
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
		PMLevelOlde = 1;			//用来区分PM2.5缓冲区用
		PM2D5_Level = 1; 
		PMLevel = 1;	
		PM2D5_Count = 0;
	}
//*********************************************************************************************************************************************
//PM2.5等级通信数据	

	if(PMLevel<=1)
	{
													//00
	}
	else if(PMLevel==2)
	{
		Level_XARU |=0x01;		//01
	}
	else if(PMLevel==3)
	{
		Level_XARU |=0x02;		//10
	}
	else
	{
		Level_XARU |=0x03;		//10		
	}		
#endif	
	
//*********************************************************************************************************************************************
//气温等级	
#if NTC_EN	
	if(AirTemperature< TARU1-1)
	{
		TLevel =1;
	}
	else if(AirTemperature<= TARU1+1)
	{
		if(TLevel<=1)
		{
			TLevel =1;
		}
		else
		{
			TLevel =2;			
		}
	}
	else if(AirTemperature< TARU2-1)
	{
		TLevel =2;
	}
	else if(AirTemperature<= TARU2+1)
	{
		if(TLevel<=2)
		{
			TLevel =2;
		}
		else
		{
			TLevel =3;			
		}
			
	}	
	else
	{
		TLevel =3;
	}	
	
//*********************************************************************************************************************************************
//气温等级通信数据		
	if(TLevel<=1)
	{
													//00
	}
	else if(TLevel==2)
	{
		Level_XARU |=0x04;		//01		
		
	}
	else 
	{
		Level_XARU |=0x08;		//10		
		
	}		
	
#endif	
	
//*********************************************************************************************************************************************
//湿度等级	
#if HUMI_EN
	if(Humidata< HARU1-5)
	{
		HumiLevel =1;
	}
	else if(Humidata<= HARU1+5)
	{
		if(HumiLevel<=1)
		{
			HumiLevel =1;
		}
		else
		{
			HumiLevel =2;			
		}
			
	}
	else if(Humidata< HARU2-5)
	{
		HumiLevel =2;
	}
	else if(Humidata<= HARU2+5)
	{
		if(HumiLevel<=2)
		{
			HumiLevel =2;
		}
		else
		{
			HumiLevel =3;			
		}
			
	}	
	else
	{
		HumiLevel =3;
	}

	if(HumiLevel<=1)
	{
													//00
	}
	else if(HumiLevel==2)
	{
		Level_XARU |=0x10;		//01		
		
	}
	else 
	{
		Level_XARU |=0x20;		//10		
		
	}	

#endif

//*********************************************************************************************************************************************
//烟雾等级	
#if GAS_EN		
	if(GASMode==0)
	{
													//00
	}
	else if(GASMode==1)
	{
		Level_XARU |=0x40;		//01		
		
	}
	else 
	{
		Level_XARU |=0x80;		//10		
		
	}	
	
#endif
	
}










