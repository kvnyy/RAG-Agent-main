//**********************************************************************************************
//
//
//**********************************************************************************************
#include ".\CTK_Library\Config.h"
#include "User_HAL/User_HAL_H/00_User_HAL.h"
#include "User_APP/User_APP_H/00_User_APP.h"

//**********************************************************************************************
xdata unsigned char Step_Customer;
xdata unsigned char RGB_Disp ;
xdata unsigned int  Second4SCount;
xdata unsigned int  Second10SCount;
xdata unsigned char Soft_Revision;
//**********************************************************************************************
bit F_WIFI_TEST;

//**********************************************************************************************
//
//**********************************************************************************************
void Test_Customer()
{
	unsigned char i;
//	unsigned int  temp;	
	Second4SCount++;
	if(Second4SCount>=60)
	{
		Second4SCount = 0;
	}
	for(i=0;i<4;i++)										
	{
		LEDBUFF[i] =	0x00;		
	}	
//**********************************************************************************************	
	if(Step_Customer>2)
	{

	
	}
//**********************************************************************************************
	if(Step_Customer==0)
	{
		PM2D5Valve2 =  0;
		
		if(F_500MS)
		{
			LEDBUFF[3] = Power_LED;
		}
		
//R		
		LEDBUFF[0] |= R_LED;		
		
		Soft_Revision = SoftRevision;
		if(Soft_Revision == 1)
		{//对应版本1.0.0
			
		}
		else if(Soft_Revision == 2)
		{//对应版本1.0.1
			LEDBUFF[3] |= SP4_LED;
		}
		else if(Soft_Revision == 3)
		{//对应版本1.0.2
			LEDBUFF[2] |= SP3_LED;
		}
		else if(Soft_Revision == 4)
		{//对应版本1.0.3
			LEDBUFF[2] |= SP3_LED;
			LEDBUFF[3] |= SP4_LED;
		}
		else if(Soft_Revision == 5)
		{//对应版本1.0.4
			LEDBUFF[1] |= SP2_LED;
		}	
		else if(Soft_Revision == 6)
		{//对应版本1.0.5
			LEDBUFF[1] |= SP2_LED;
			LEDBUFF[3] |= SP4_LED;
		}		
		else if(Soft_Revision == 7)
		{//对应版本1.0.6
			LEDBUFF[1] |= SP2_LED;
			LEDBUFF[2] |= SP3_LED;
		}		
		else if(Soft_Revision == 8)
		{//对应版本1.0.7
			LEDBUFF[1] |= SP2_LED;
			LEDBUFF[2] |= SP3_LED;			
			LEDBUFF[3] |= SP4_LED;
		}	
		else if(Soft_Revision == 9)
		{//对应版本1.0.8
			LEDBUFF[0] |= SP1_LED;
	
		}		
		else if(Soft_Revision == 10)
		{//对应版本1.0.9
			LEDBUFF[0] |= SP1_LED;
			LEDBUFF[3] |= SP4_LED;					
		}		
		else if(Soft_Revision == 11)
		{//对应版本1.1.0
			LEDBUFF[0] |= SP1_LED;
			LEDBUFF[2] |= SP3_LED;			
		}	
		else if(Soft_Revision == 12)
		{//对应版本1.1.1
			LEDBUFF[0] |= SP1_LED;
			LEDBUFF[2] |= SP3_LED;			
			LEDBUFF[3] |= SP4_LED;		
		}	
		else if(Soft_Revision == 13)
		{//对应版本1.1.2
			LEDBUFF[0] |= SP1_LED;
			LEDBUFF[1] |= SP2_LED;	
		}
		else if(Soft_Revision == 14)
		{//对应版本1.1.3
			LEDBUFF[0] |= SP1_LED;
			LEDBUFF[1] |= SP2_LED;	
			LEDBUFF[3] |= SP4_LED;				
		}
		else if(Soft_Revision == 15)
		{//对应版本1.1.4
			LEDBUFF[0] |= SP1_LED;
			LEDBUFF[1] |= SP2_LED;				
			LEDBUFF[2] |= SP3_LED;			
	
		}
		else if(Soft_Revision == 16)
		{//对应版本1.1.5
			LEDBUFF[0] |= SP1_LED;
			LEDBUFF[1] |= SP2_LED;				
			LEDBUFF[2] |= SP3_LED;			
			LEDBUFF[3] |= SP4_LED;		
		}		
	}
	else if(Step_Customer==1)
	{
		if(F_500MS)
		{
			LEDBUFF[3] = Sleep_LED;
		}	
//G			
		LEDBUFF[1] |= G_LED;			
		

	}		
	else if(Step_Customer==2)
	{
		if(F_500MS)
		{
			LEDBUFF[3] = Auto_LED;
		}	
//B						
			LEDBUFF[2] |= B_LED;	

		
	}
	else if(Step_Customer==3)
	{ //

		if(!F_500MS)
		{
			LEDBUFF[1] = SP2_LED;	
		}

	}		
	else if(Step_Customer==4)
	{

		Second10SCount++;

		if(Second10SCount==100)
		{//10秒
			if(RPM1==0)
			{ //
				
				BuzCall(251,20,80);
				
			}
		}
		
		if(Second10SCount>=200)
		{
			Second10SCount = 200;
		}
		
		if(RPM1 >= 500)
		{
			LEDBUFF[0] = SP1_LED;
			LEDBUFF[1] = SP2_LED;	
			LEDBUFF[2] = SP3_LED;	
			LEDBUFF[3] = SP4_LED;	
			
			if(Second4SCount>10)
			{
				Step_Customer++;
				Second4SCount = 0;
				
			}
		}
		else if(RPM1 >= 400)
		{
			LEDBUFF[0] = SP1_LED;
			LEDBUFF[1] = SP2_LED;	
			LEDBUFF[2] = SP3_LED;	
			Second4SCount = 0;
		}
		else if(RPM1 >= 300)
		{
			LEDBUFF[0] = SP1_LED;
			LEDBUFF[1] = SP2_LED;			
			Second4SCount = 0;
		}
		else if(RPM1 >= 200)
		{
			LEDBUFF[0] = SP1_LED;
			Second4SCount = 0;
		}
		else
		{
			Second4SCount = 0;
		}
		
		
	}
	else if(Step_Customer==5)
	{

		if(!PM2D5Valve2)
		{ //粉尘传感器异常  空气质量灯闪烁
			if(!F_500MS)
			{			
				LEDBUFF[0] |= R_LED;	
				
			}
			
		}
		else
		{
				Step_Customer++;
				Second4SCount = 0;
		}		


	}	
	else if(Step_Customer==6)
	{
		if((F_VCC_ERR)||(F_VCC_Over)||(F_VCC_Low))
		{
			if(!F_500MS)
			{			
				LEDBUFF[0] |= R_LED;	
				
			}			
			
		}
		else
		{
				Step_Customer++;
				Second4SCount = 0;			
		}
		
	}		
	else
	{
		if(Second4SCount < 50)
		{
			
			for(i=0;i<4;i++)										
			{
				LEDBUFF[i] =	0xFF;		
			}
			FANMode = 1;
			F_RiseTune = 0;
			F_Sleep = 0;

		}
		else
		{
			F_POWERON = 0;
			Step_Customer = 0;
			F_Customer_Test = 1;
			OpenMotor1();				//上电重新寻找起始位置
			F_ChipSunTest1 = 0;
			F_ChipSunTest = 0;				
			F_MotorON = 0;		

			CloseMashine();
			
		}
	}
}



		








