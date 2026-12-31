//*************************************************************************************************************************** 
//
//*************************************************************************************************************************** 
#include "User_HAL/User_HAL_H/00_User_HAL.h"
#include "User_APP/User_APP_H/00_User_APP.h" 
//*************************************************************************************************************************** 
#define AD_24V_MAINLOOP_TIME_MS    (10)                        //周期ms 

//*************************************************************************************************************************** 
xdata TimeDly_t s_AD_24V_TimeDly;                      //

//*************************************************************************************************************************** 
xdata unsigned  int  ADvalue1, ADvalue1Acc; 
xdata unsigned  char ReadTimes;						//AD采样次数
xdata unsigned  int  ADvalueMax;					//18次AD采样的最大值
xdata unsigned  int  ADvalueMin;					//18次AD采样的最小值

xdata unsigned  int  ADvalue_GC[100];
xdata unsigned  char ReadTimes1;	
//*************************************************************************************************************************** 
bit F_VCC_ERR;
bit F_VCC_Over;
bit F_VCC_Normal;
bit F_VCC_Low;



//*************************************************************************************************************************** 
//放10ms旗标里
//*************************************************************************************************************************** 		
void Get_VCC_AD_MAINLOOP()
{
	if(TimeDly_ms(&s_AD_24V_TimeDly,AD_24V_MAINLOOP_TIME_MS) == 1)
	{	
		ADvalue1 = Get_ADC(VCC_AD_CHANNEL);			//取得ADC值
		Delay1ms(1);
		ADvalue1 = Get_ADC(VCC_AD_CHANNEL);			//取得ADC值		
		ADvalue1Acc += ADvalue1;          	//ADC值累加

//*************************************************************************************************************************** 
	//最大值和最小值
		if(ReadTimes == 0)
		{	//第一次，最大最小值为当前值
			ADvalueMax=ADvalue1;
			ADvalueMin=ADvalue1;
		}
		else
		{
			if(ADvalueMax<ADvalue1)
			{	//最大值小于当前值，则被当前值取代
				ADvalueMax=ADvalue1;
			}
			else if(ADvalueMin>ADvalue1)
			{//最小值大于当前值，则被当前值取代
				ADvalueMin=ADvalue1;
			}
		}
//*************************************************************************************************************************** 
		ReadTimes++;                        //累加次数自加1
		if(ReadTimes >= 2)									//10次
		{
			ReadTimes = 0;
			//减去最大最小值 
//			ADvalue1Acc = ADvalue1Acc-ADvalueMax-ADvalueMin;
			//求平均
			ADvalue1Acc = (ADvalue1Acc>>1);
			
			ADvalue_GC[ReadTimes1++] = ADvalue1Acc;
			if(ReadTimes1>99)
			{
				ReadTimes1 = 0;
			}
//*************************************************************************************************************************** 			
			if((ADvalue1Acc<AD_OPENDATA)||(ADvalue1Acc>AD_SHORTDATA))
			{ //开路或短路
				F_VCC_ERR = 1;			
				if(F_VCC_Normal)
				{//当电压正常过后又低于20V，则存储数据
					F_VCC_Normal = 0;
					F_EEPROMLife = 1;
					Eeprom_Save_fun();

				}
			}
			else 
			{
				F_VCC_ERR = 0;	

				if(ADvalue1Acc > VCC_28V_Over)
				{
					F_VCC_Over = 1;

				}
				else if(ADvalue1Acc < VCC_26V_Normal)
				{
					F_VCC_Over = 0;
					
				}
		
				if(ADvalue1Acc > VCC_22V_Normal)
				{
					F_VCC_Normal = 1;				
					
				}
			
				if(ADvalue1Acc < VCC_18V_Low)
				{
					F_VCC_Low = 1;
					if(F_VCC_Normal)
					{//当电压正常过后又低于20V，则存储数据
						F_VCC_Normal = 0;
						F_EEPROMLife = 1;
						Eeprom_Save_fun();
						
					}
					
				}
				else
				{
					F_VCC_Low = 0;
					
				}				

			}			

			ADvalue1Acc = 0;		//清0
		}
	}


}


