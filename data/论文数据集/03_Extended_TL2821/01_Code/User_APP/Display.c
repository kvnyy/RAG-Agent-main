//*********************************************************************************************************************************************		
#include ".\CTK_Library\Config.h"
//*********************************************************************************************************************************************		
#include "User_HAL/User_HAL_H/00_User_HAL.h"
#include "User_APP/User_APP_H/00_User_APP.h"
//*********************************************************************************************************************************************	
#define DISP_MAINLOOP_TIME_MS    	(10)                        			//周期ms 
#define DISP_Time_RGB								(2000/DISP_MAINLOOP_TIME_MS)

#define RGB_ON_Time								(2600/DISP_MAINLOOP_TIME_MS)
#define RGB_OFF_Time							(1500/DISP_MAINLOOP_TIME_MS)
#define RGB_Duty_First						6000                        			//
#define RGB_Duty_Min							5200                        			//最小占空比
#define Valve_Duty_ON							3	                        				//步进																		
#define Valve_Duty_OFF						5	                        				//步进		

#define White_Duty_Min						0                        			//
#define White_Duty_Max						6000                        			//最小占空比

#define White_Duty_ON							10 	                        				//步进																		
#define White_Duty_OFF						40	                        				//步进	

#define White_ON_Time							(2600/DISP_MAINLOOP_TIME_MS)
#define White_OFF_Time						(1500/DISP_MAINLOOP_TIME_MS)

//*********************************************************************************************************************************************	
xdata TimeDly_t Disp_Data_TimeDly;                      //

//*********************************************************************************************************************************************	
xdata uint8_t Disp_Order1;
xdata uint8_t Disp_Order2;
xdata uint8_t Flick_Order;
xdata uint8_t RGB_Disp_3S=0;
xdata uint8_t Disp_100ms=0;
xdata uint16_t Disp_1s5_ON;
xdata uint16_t Disp_1s5_OFF;
xdata uint16_t Duty_R;
xdata uint16_t Duty_G;
xdata uint16_t Duty_B;
xdata uint16_t Duty_White;
xdata uint16_t Time_RGB_Cnt;
xdata uint8_t RGB_LED_State;
//xdata uint8_t RGB_SET_State;

bit RGB_R;
bit RGB_G;
bit RGB_B;
bit LED_Life_Flag;

bit F_POWERON_First;
bit F_RGB_ON_First = 1;
bit F_RGB_ON_HUXI;
bit F_RGB_OFF_HUXI;
bit F_RGB_OFF_ON;

//*********************************************************************************************************************************************	
void RGB_ON_Disp_LED();

	
	
//*********************************************************************************************************************************************	
//白灯呼吸渐亮控制
//*********************************************************************************************************************************************	
//void White_ON_Control()
//{
//	if(Disp_1s5_ON < White_ON_Time)
//	{
//		if(Disp_1s5_ON == 1)
//		{//起始占空比
//			Duty_White = White_Duty_Min;
//		}
//		else
//		{
//			Duty_White += White_Duty_ON;
//		}
//		PWM0D_Set(4000,Duty_White);
//	}
//	else
//	{
//		PWM0D_Set(4000,6000);	
//		
//	}

//}	


//*********************************************************************************************************************************************	
//白灯呼吸渐灭控制
//*********************************************************************************************************************************************	
//void White_OFF_Control()
//{
//	if(Disp_1s5_OFF < White_OFF_Time)
//	{
//		if(Disp_1s5_OFF == 1)
//		{//起始占空比
//			Duty_White = White_Duty_Max;
//		}
//		else
//		{
//			Duty_White -= White_Duty_OFF;
//		}
//		PWM0D_Set(4000,Duty_White);
//	}
//	else
//	{
//		PWM0D_Set(4000,0);	
//		
//	}
//}	
	
//*********************************************************************************************************************************************	
//白灯呼吸控制
//*********************************************************************************************************************************************	
//void White_LED_Control()
//{
////	if((F_Disp_OFF)	||(F_RGB_ON_First) ||(F_KeyPress_1S)||((!F_Disp_OFF)&&(F_RGB_ON_20S)))	
//	if(F_RGB_ON_First)
//	{
//		White_ON_Control();
//		
//	}
//	else if(F_Disp_OFF)
//	{//关闭
//		White_OFF_Control();
//		
//		
//	}
//	else
//	{
//		PWM0D_Set(4000,6000);	
//		
//	}

//	
//}
	



//*********************************************************************************************************************************************	
//10ms扫描  红灯渐亮控制
//*********************************************************************************************************************************************	
void R_ON_Control()
{
	if(RGB_R == LED_RGB_ON)
	{
		if(Disp_1s5_ON == 1)
		{//起始占空比
			Duty_R = RGB_Duty_First;
		}
		else
		{
			Duty_R -= Valve_Duty_ON;
		}
		PWM0A_Set(4000,Duty_R);
	}
	else
	{
		PWM0A_Set(4000,6000);
	}

}

//*********************************************************************************************************************************************	
//10ms扫描  红灯渐灭控制
//*********************************************************************************************************************************************	
void R_OFF_Control()
{
	if(RGB_R == LED_RGB_ON)
	{

		Duty_R += Valve_Duty_OFF;
		
		PWM0A_Set(4000,Duty_R);
	}
	else
	{
		PWM0A_Set(4000,6000);
	}

}

//*********************************************************************************************************************************************	
//10ms扫描  绿灯渐亮控制
//*********************************************************************************************************************************************	
void G_ON_Control()
{
	if(RGB_G == LED_RGB_ON)
	{
		if(Disp_1s5_ON == 1)
		{//起始占空比
			Duty_G = RGB_Duty_First;	
			
		}
		else
		{
			Duty_G -= Valve_Duty_ON;
		}
		PWM0B_Set(4000,Duty_G);
	}
	else
	{
		PWM0B_Set(4000,6000);
	}	

}

//*********************************************************************************************************************************************	
//10ms扫描  绿灯渐灭控制
//*********************************************************************************************************************************************	
void G_OFF_Control()
{
	if(RGB_G == LED_RGB_ON)
	{

		Duty_G += Valve_Duty_OFF;
		
		PWM0B_Set(4000,Duty_G);
	}
	else
	{
		PWM0B_Set(4000,6000);
	}

}

//*********************************************************************************************************************************************	
//10ms扫描  蓝灯渐亮控制
//*********************************************************************************************************************************************	
void B_ON_Control()
{
	if(RGB_B == LED_RGB_ON)
	{
		if(Disp_1s5_ON == 1)
		{//起始占空比
			Duty_B = RGB_Duty_First;
		}
		else
		{
			Duty_B -= Valve_Duty_ON;
		}
		PWM0C_Set(4000,Duty_B);
	}
	else
	{
		PWM0C_Set(4000,6000);
	}

}


//*********************************************************************************************************************************************	
//10ms扫描  蓝灯渐灭控制
//*********************************************************************************************************************************************	
void B_OFF_Control()
{
	if(RGB_B == LED_RGB_ON)
	{

		Duty_B += Valve_Duty_OFF;
		
		PWM0C_Set(4000,Duty_B);
	}
	else
	{
		PWM0C_Set(4000,6000);
	}

}

//*********************************************************************************************************************************************	
//10ms扫描  蓝灯渐灭控制
//*********************************************************************************************************************************************	
void RGB_OFF_Control()
{
	Disp_1s5_ON = 0;
	Disp_1s5_OFF++;
	if(Disp_1s5_OFF < RGB_OFF_Time)
	{
		RGB_LED_State = 2;
		R_OFF_Control();
		G_OFF_Control();
		B_OFF_Control();			

	}
	else
	{//熄灭
		Disp_1s5_OFF = RGB_OFF_Time;
		PWM0A_Set(4000,6000);
		PWM0B_Set(4000,6000);
		PWM0C_Set(4000,6000);
		RGB_LED_State = 3;
		
	}

}
//*********************************************************************************************************************************************	
//10ms扫描  蓝灯渐灭控制
//*********************************************************************************************************************************************	
void RGB_ON_Control()
{
//渐亮	1.5,秒		
	Disp_1s5_OFF = 0;
	
	Disp_1s5_ON++;
	
	if(F_RGB_ON_First)
	{//RGB淡进淡出时禁止变化
		if(Disp_1s5_ON >= 150)
		{
			F_RGB_ON_First = 0;
			
		}
	}	
	
	
	if(Disp_1s5_ON < RGB_ON_Time)
	{//1.5秒调整150次
		
		R_ON_Control();
		G_ON_Control();
		B_ON_Control();
		RGB_LED_State = 0;
		
	}
	else
	{//

		
		RGB_LED_State = 1;
		
		RGB_ON_Disp_LED();
		

	}	
}



//*********************************************************************************************************************************************	
//10ms扫描
//*********************************************************************************************************************************************	
void RGB_Control()
{
	if((F_KeyPress_1S)&&(WorkMode==6))
	{
		PWM0A_Set(4000,6000);
		PWM0B_Set(4000,6000);
		PWM0C_Set(4000,6000);		
	}
	else if(F_KeyPress_1S)
	{//长按呼吸效果
		
		if(RGB_LED_State == 0)
		{
			RGB_ON_Control();
		}
		else
		{
			RGB_OFF_Control();
			if(RGB_LED_State ==3 )
			{
				F_KeyPress_1S = 0;
				Time_RGB_Cnt = DISP_Time_RGB;
			}
		}


	}
//	else if((F_RGB_ON)&&((!F_Disp_OFF)&&(WorkMode!=2)))
	else if(F_RGB_ON)
	{
		if((F_Disp_OFF)&&(WorkMode==2))
		{
			RGB_OFF_Control();		
			F_RGB_OFF_ON =1;
		}
		else if((F_RGB_OFF_ON)&&(WorkMode==2))
		{
			RGB_ON_Control();
			if(Disp_1s5_ON >= RGB_ON_Time)
			{
				F_RGB_OFF_ON =0;
			}
		}
		else
		{
			F_RGB_OFF_ON =0;
			Time_RGB_Cnt = 0;
			
			RGB_ON_Disp_LED();
	
		}
	}
	
//	else if((F_Disp_OFF)||(F_Sleep))
	else if(F_Disp_OFF)
	{//关闭
		RGB_OFF_Control();
		
		
	}
	else
	{//PWM控制
//*********************************************************************************************************************************************	
		if(Time_RGB_Cnt)
		{
			Time_RGB_Cnt--;
			PWM0A_Set(4000,6000);
			PWM0B_Set(4000,6000);
			PWM0C_Set(4000,6000);			
		}
		else
		{
			RGB_ON_Control();
		}

	}
	
	
}



//*********************************************************************************************************************************************	
//10ms
//*********************************************************************************************************************************************	
void Disp_Data_MainLOOP()
{
	if(TimeDly_ms(&Disp_Data_TimeDly,DISP_MAINLOOP_TIME_MS) == 1)
	{
		if(F_ChipSunTest)
		{
			return;
		}
		
		if(F_POWERON_First)
		{
			if(Disp_100ms==2)
			{
				F_POWERON_First = 0;
				F_Disp_OFF = 0;
			}
		}
		
		if((F_DustERR)||(F_MotoerERR))
		{//告警
			LED_Life_Flag = LED_Life_ON;
			F_POWERON = 0;
			F_Disp_OFF = 1; 
			PWM0A_Set(4000,6000);
			PWM0B_Set(4000,6000);
			PWM0C_Set(4000,6000);			
			DATAB |= 0xF8;	
			return;
		}		
		
		
		
		Disp_100ms++;
		if(Disp_100ms>9)
		{
			Disp_100ms = 0;
		
			Flick_Order++;
			if(Flick_Order>9)
			{
				Flick_Order = 0;
			}
			
			if((F_Custom_Test)&&(!F_Custom_Test1))
			{
	//*********************************************************************************************************************************************			
	//
				RGB_Disp_3S++;
				if(RGB_Disp_3S<=10)
				{
					RGB_R = LED_RGB_ON;
					RGB_G = LED_RGB_OFF; 
					RGB_B = LED_RGB_OFF;	
					if(!F_PM25_OK)
					{
						RGB_Disp_3S = 1;

					}

					
				}
				else if(RGB_Disp_3S<=20)
				{
					RGB_R = LED_RGB_OFF;
					RGB_G = LED_RGB_OFF;
					RGB_B = LED_RGB_ON; 	
					if(RPM1<100)
					{
						RGB_Disp_3S = 11;
					}
						
				}			
				else if(RGB_Disp_3S<=30)
				{
					RGB_R = LED_RGB_OFF;
					RGB_G = LED_RGB_ON; 
					RGB_B = LED_RGB_OFF;					
						
				}			
				else 
				{
	//				RGB_Disp_3S = 31;
	//				RGB_R = LED_OFF;
	//				RGB_G = LED_ON;	
	//				RGB_B = LED_OFF;	
					F_Custom_Test1 = 1;
					F_EEPROMLife = 1;
				}
				
			}
			
//			else if(F_KeyPress_1S)
//			{//长按呼吸效果

//			}				
			else if(F_Display_PM)
			{
				if(F_RGB_ON_First)
				{//RGB淡进淡出时禁止变化
					if(Disp_1s5_ON >= 150)
					{
						F_RGB_ON_First = 0;
						
					}
				}
				else 
				{
					RGB_Data();		
				}
			}
			else
			{
				RGB_R = LED_RGB_OFF;
				RGB_G = LED_RGB_ON;	
				RGB_B = LED_RGB_OFF;		
				
			}
	//*********************************************************************************************************************************************			
	//		

			if((F_Custom_Test)&&(!F_Custom_Test1))
			{
				LED_Life_Flag = LED_Life_ON;
			}
			else if(F_LifeOver)
			{
				if(Flick_Order<5)
				{
					LED_Life_Flag = LED_Life_ON;
				}
				else
				{
					LED_Life_Flag = LED_Life_OFF;
				}				
			}	
			else
			{
				LED_Life_Flag = LED_Life_OFF;		
			}
		}
//*********************************************************************************************************************************************	
		RGB_Control();
//		White_LED_Control();
	
	}
}

//*********************************************************************************************************************************************	
//1ms扫描
//*********************************************************************************************************************************************	
void Display_LED()
{
//*********************************************************************************************************************************************		
	Disp_Order1++;	
	if(Disp_Order1>29)
	{
		Disp_Order1 = 0;
		
	}
//*********************************************************************************************************************************************		
	Disp_Order2++;		
	if(Disp_Order2>29)
	{
		Disp_Order2 = 0;
		
	}		
	

	if(F_ChipSunTest)
	{
//*********************************************************************************************************************************************		
//芯阳厂测另有指示		
		

	}		
	else if((F_Disp_OFF)	||(F_RGB_ON_First) ||(F_KeyPress_1S)||((!F_Disp_OFF)&&(F_RGB_ON_20S)))	
//	if((F_KeyPress_1S)||((!F_Disp_OFF)&&(F_RGB_ON_20S)))	
//	if((F_KeyPress_1S)||(F_RGB_ON_20S))		
	{//全部关闭 除了寿命LED
//		DATAB &= 0x07;
//		LED_Sleep = LED_OFF;        		
		DATAB |= 0xF8;		
    LED_Life = LED_Life_Flag;  
		
//		if(Disp_Order2<5)
//		{
//			LED_Life = LED_Life_Flag;	
//		}
//		else
//		{
//			LED_Life = LED_Life_OFF;
//		}
	}
	else
	{//根据需要显示


		if(WorkMode==1)
		{//选中的模式的灯亮度为100%，其他模式灯的亮度为40%
			LED_Auto  = LED_ON;
			LED_Life = LED_Life_Flag;
			
			if(Disp_Order2<Day_NO_Select)		
			{
				LED_Sleep = LED_ON;
				LED_SP1 = LED_ON;	
				LED_SP2 = LED_ON;	
				LED_SP3 = LED_ON;	
//				LED_Life = LED_Life_Flag;			
			}
			else
			{
				LED_Sleep = LED_OFF;
				LED_SP1 = LED_OFF;	
				LED_SP2 = LED_OFF;	
				LED_SP3 = LED_OFF;					
//				LED_Life = LED_Life_OFF;	
				
			}				
	
		}
		else if(WorkMode==2)
		{//选中的模式的灯亮度为100%，其他模式灯的亮度为40%     10秒前
			LED_Sleep = LED_ON;
			LED_Life = LED_Life_Flag;
				
			if(Disp_Order2<Day_NO_Select)			
			{
				LED_Auto = LED_ON;
				LED_SP1 = LED_ON;	
				LED_SP2 = LED_ON;	
				LED_SP3 = LED_ON;	
//				LED_Life = LED_Life_Flag;	
			}
			else
			{
				LED_Auto = LED_OFF;
				LED_SP1 = LED_OFF;	
				LED_SP2 = LED_OFF;	
				LED_SP3 = LED_OFF;	
//				LED_Life = LED_Life_OFF;					
				
			}				
	
		}		
		else if(WorkMode==3)
		{//选中的模式的灯亮度为100%，其他模式灯的亮度为40%
			LED_SP1  = LED_ON;
			LED_Life = LED_Life_Flag;
			
			if(Disp_Order2<Day_NO_Select)		
			{
				LED_Sleep = LED_ON;
				LED_Auto = LED_ON;	
				LED_SP2 = LED_ON;	
				LED_SP3 = LED_ON;	
//				LED_Life = LED_Life_Flag;				
			}
			else
			{
				LED_Sleep = LED_OFF;
				LED_Auto = LED_OFF;	
				LED_SP2 = LED_OFF;	
				LED_SP3 = LED_OFF;					
//				LED_Life = LED_Life_OFF;					
				
			}				
	
		}		
		else if(WorkMode==4)
		{//选中的模式的灯亮度为100%，其他模式灯的亮度为40%
			LED_SP2  = LED_ON;
			LED_Life = LED_Life_Flag;
			
			if(Disp_Order2<Day_NO_Select)		
			{
				LED_Sleep = LED_ON;
				LED_Auto = LED_ON;	
				LED_SP1 = LED_ON;	
				LED_SP3 = LED_ON;	
//				LED_Life = LED_Life_Flag;				
			}
			else
			{
				LED_Sleep = LED_OFF;
				LED_Auto = LED_OFF;	
				LED_SP1 = LED_OFF;	
				LED_SP3 = LED_OFF;					
//				LED_Life = LED_Life_OFF;										
			}				
	
		}	
		else if(WorkMode==5)
		{//选中的模式的灯亮度为100%，其他模式灯的亮度为40%
			LED_SP3  = LED_ON;
			LED_Life = LED_Life_Flag;
			
			if(Disp_Order2<Day_NO_Select)		
			{
				LED_Sleep = LED_ON;
				LED_Auto = LED_ON;	
				LED_SP1 = LED_ON;	
				LED_SP2 = LED_ON;	
//				LED_Life = LED_Life_Flag;					
			}
			else
			{
				LED_Sleep = LED_OFF;
				LED_Auto = LED_OFF;	
				LED_SP1 = LED_OFF;	
				LED_SP2 = LED_OFF;					
//				LED_Life = LED_Life_OFF;					
				
			}				
	
		}
		else
		{
			if(F_KeyPress_1S)
			{
				if(Flick_Order<5)
				{
					LED_Life = LED_Life_ON;
				}
				else
				{
					LED_Life = LED_Life_OFF;
					
				}
				LED_Sleep = LED_OFF;
				LED_Auto = LED_OFF;	
				LED_SP1 = LED_OFF;	
				LED_SP2 = LED_OFF;					
				LED_SP3 = LED_OFF;							
			}
			else
			{
				LED_Life = LED_Life_ON;
				if(Disp_Order2<Day_NO_Select)		
				{
					LED_Sleep = LED_ON;
					LED_Auto = LED_ON;	
					LED_SP1 = LED_ON;	
					LED_SP2 = LED_ON;	
					LED_SP3 = LED_ON;
				}
				else
				{
					LED_Sleep = LED_OFF;
					LED_Auto = LED_OFF;	
					LED_SP1 = LED_OFF;	
					LED_SP2 = LED_OFF;					
					LED_SP3 = LED_OFF;					
					
				}					
			}
			
			
		}
		
	}
	

}





//*********************************************************************************************************************************************	
//10ms
//*********************************************************************************************************************************************	
void RGB_ON_Disp_LED()
{
	Disp_1s5_OFF = 0;
	Disp_1s5_ON = RGB_ON_Time;
	if(RGB_R == LED_RGB_ON)
	{
		Duty_R = RGB_Duty_Min;
		
	}
	else
	{
		Duty_R = 6000;
	}
	PWM0A_Set(4000,Duty_R);


	if(RGB_G == LED_RGB_ON)
	{
		Duty_G = RGB_Duty_Min;
		
	}
	else
	{
		Duty_G = 6000;
	}
	PWM0B_Set(4000,Duty_G);			

	if(RGB_B == LED_RGB_ON)
	{
		Duty_B = RGB_Duty_Min;
		
	}
	else
	{
		Duty_B = 6000;
	}
	PWM0C_Set(4000,Duty_B);		

}



//*********************************************************************************************************************************************	
//
//*********************************************************************************************************************************************	
void RGB_Data()
{
	if(PMLevel==1)
	{
		RGB_R = LED_RGB_OFF;
		RGB_G = LED_RGB_ON; 
		RGB_B = LED_RGB_OFF;					
	}
	else if(PMLevel==2)
	{
		RGB_R = LED_RGB_ON;
		RGB_G = LED_RGB_ON; 
		RGB_B = LED_RGB_OFF;					
	}
	else 
	{
		RGB_R = LED_RGB_ON;
		RGB_G = LED_RGB_OFF; 
		RGB_B = LED_RGB_ON;					
	}

}

	