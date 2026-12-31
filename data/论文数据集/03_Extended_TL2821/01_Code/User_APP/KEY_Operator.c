//*************************************************************************************************************************** 
//Copyright: chipsun 2020
//File name: key_operator.c
//Author: 
//Version: V00
//Description:按键处理函数
//Others:
//Log:20201113 初版
//*************************************************************************************************************************** 
#include "User_HAL/User_HAL_H/00_User_HAL.h"
#include "User_APP/User_APP_H/00_User_APP.h"

//*************************************************************************************************************************** 
xdata uint8_t g_KeyType = 0;             //按键命令

//*************************************************************************************************************************** 
#define KEYOPERATOR_MAINLOOP_TIME_MS    (10)                        //周期ms 

#define KEYONTIME_1s         (1000/KEYOPERATOR_MAINLOOP_TIME_MS)    //长按1s
#define KEYONTIME_3s         (3000/KEYOPERATOR_MAINLOOP_TIME_MS) 	  //长按3S
#define KEYONTIME_5s         (5000/KEYOPERATOR_MAINLOOP_TIME_MS) 	  //长按5S
#define KEYONTIME_10s        (10000/KEYOPERATOR_MAINLOOP_TIME_MS)   //长按10S 
#define KEYONTIME_20s        (20000/KEYOPERATOR_MAINLOOP_TIME_MS)   //长按12S 

//*************************************************************************************************************************** 
xdata TimeDly_t s_keyoperator_TimeDly;                      //

xdata uint16_t key_value_temp;                          //按键值 防抖用
xdata uint16_t key_value_temp_old;
xdata uint16_t keypresscount;
xdata uint16_t NOPressTime;

xdata uint8_t Second60S_PowerON = 0;

//*************************************************************************************************************************** 
bit KEYFlag1;
bit KEYFlag2;
bit KEYFlag3;
bit KEYFlag4;
bit F_Sleep_5S;

//*************************************************************************************************************************** 
bit F_POWERON;
bit F_Auto;
bit F_Life_Clear;

//*************************************************************************************************************************** 
//void MODE_KeyScan_Deal(void);

//*************************************************************************************************************************** 
//* Function       : key_operator_mainloop
//* Description    : 按键操作
//* Arguments      : none
//* Return         : none
//*************************************************************************************************************************** 
void KEY_Operator_Mainloop(void)
{
	if(TimeDly_ms(&s_keyoperator_TimeDly,KEYOPERATOR_MAINLOOP_TIME_MS) == 1)
	{

		key_value_temp = GetkeyValue_fun();
//*************************************************************************************************************************** 
//防抖处理，其它无效处理 		
		if(key_value_temp == 0)
		{//按键未按下
			NOPressTime++;
			keypresscount = 0;
			key_value_temp_old = 0;
			
			if(NOPressTime>=2500) NOPressTime=2501;			

			if(NOPressTime==20)
			{

			}
			
			if(NOPressTime==500)
			{ //5秒
				if(F_Sleep_5S)
				{
					F_Sleep_5S = 0;
					F_Sleep = 1;
				}	
			}
			
//*************************************************************************************************************************** 
//放开有效		
			if(KEYFlag1)											//IO_KEY1的短按功能
			{ //POWER
				KEYFlag1=0;	

				if(Step_Customer==7)
				{
					Step_Customer = 0;
					F_Customer_Test = 1;
					
					F_ChipSunTest1 = 0;
					F_ChipSunTest = 0;				
					F_MotorON = 0;
					
				}
				
				if(F_ChipSunTest)
				{ //厂测

				}
				else if(!F_Customer_Test)
				{ //天瑞厂测
					if(Step_Customer==0)
					{
						Step_Customer++;
						BuzCall(1,20,10);
						RGB_Disp = 1;
					}
//					else if(Step_Customer==1)
//					{
//						RGB_Disp++;
//						BuzCall(1,20,10);
//						if(RGB_Disp>3)
//						{
//							Step_Customer++;
//							F_POWERON = 1;
//							
//						}
//						
//					}

				}				
				else
				{ //因开关机铃音较长，会互相抢，所以最近的一次开关机要响完整 且不能被非美音抢
					
					Beep_Count = 0;

					if(F_Sleep)
					{
						F_Sleep = 0;
						F_Sleep_5S = 1;

						F_Beautiful_1short = 1;
						

					}		
					else if((F_VCC_ERR)||(F_VCC_Over)||(!F_VCC_Normal))
					{
						BuzCall(2,20,10);						//3短音
						F_POWERON = 0; 
						
					}					
					else if(F_POWERON)
					{
						F_POWERON = 0;
						F_RiseTune = 0;
						F_DownTune = 1;						//关机铃音

					}
					else
					{
						F_POWERON = 1;
						F_RiseTune = 1;						//开机铃音
						F_DownTune = 0;
						CloseMotor1();

					}	
		
				}
			}	

			if(KEYFlag2)											//IO_KEY2的短按功能
			{ //Sleep
				KEYFlag2=0;	
				
				if(F_ChipSunTest)
				{ //厂测

				}
				else if(!F_Customer_Test)
				{ //天瑞厂测
					if(Step_Customer==1)
					{
						Step_Customer++;
						BuzCall(1,20,10);
					
					}
				}				
				else if(F_POWERON)
				{
					if(!F_RiseTune)
					{
						Beep_Count = 0;
						F_Beautiful_1short = 1;
					}
					
					if(F_Sleep)
					{
						F_Sleep = 0;
						F_Sleep_5S = 1;
						
					}	
					else
					{
						F_Sleep_5S =0x01;	 
						F_Auto = 0;
						WorkMode=2;			//睡眠模式
					}

				}					

			}
			if(KEYFlag3)											//IO_KEY3的短按功能
			{ //Auto
				KEYFlag3=0;	
				
				if(F_ChipSunTest)
				{ //厂测

				}
				else if(!F_Customer_Test)
				{ //天瑞厂测
					if(Step_Customer==2)
					{
						Step_Customer++;
						BuzCall(1,20,10);
						CloseMotor1();
					}
				}				
				else if(F_POWERON)
				{
					if(!F_RiseTune)
					{
						Beep_Count = 0;
						F_Beautiful_1short = 1;
					}
					
					if(F_Sleep)
					{
						F_Sleep = 0;
						F_Sleep_5S = 1;

					}
					else 
					{
						F_Sleep_5S = 0;
						F_Auto =0x01;	
						WorkMode=1;		//自动模式
					}

				}
			}
			if(KEYFlag4)											//IO_KEY3的短按功能
			{ //
				KEYFlag4=0;	
				if(F_ChipSunTest)
				{ //厂测

				}
				else if(!F_Customer_Test)
				{ //天瑞厂测
					if(Step_Customer==3)
					{
						Step_Customer++;
						BuzCall(1,20,10);
						
						F_Step1_On = 0;	
					}
				}				
				else if(F_POWERON)
				{
					
					if(!F_RiseTune)
					{
						Beep_Count = 0;
						F_Beautiful_1short = 1;
					}
					
					if(F_Sleep)
					{
						F_Sleep = 0;
						F_Sleep_5S = 1;

					}
					else 
					{
						
						if(WorkMode)
						{
							WorkMode =0;		//手动模式
							FANMode = 1;
							
							F_Sleep_5S = 0;						
							F_Auto = 0;								
							
						}
						else
						{
							FANMode++;
							if(FANMode>4)
							{
								FANMode = 1;
							}
						}
						
						
					}					
					
				}	
			}			

		}
		else
		{//有按键值
			if(key_value_temp == key_value_temp_old)
			{ 
				
				NOPressTime = 0;	
				keypresscount++;
				if(keypresscount>60000) keypresscount =60000;
				
				if(keypresscount == 2)
				{	
//*************************************************************************************************************************** 		
					if(key_value_temp == 0x01)
					{ //按键1 短按  功能
						KEYFlag1 =1;

					}		
					if(key_value_temp == 0x02)
					{ //按键2 短按  功能
						KEYFlag2 =1;

					}	
					if(key_value_temp == 0x03)
					{ //按键3 短按  功能
						KEYFlag3 =1;

					}	
					if(key_value_temp == 0x04)
					{ //按键4 短按  功能
						KEYFlag4 =1;

					}	
					
				}
				
				if(keypresscount == 300)
				{	//3S
//*************************************************************************************************************************** 	
					if(key_value_temp == 0x01)
					{//
						KEYFlag1 =0;
						
					}
					
					if(key_value_temp == 0x02)
					{//长按3S 睡眠按键  
						KEYFlag2 =0;
						
						if(F_POWERON)
						{							
							if((F_LifeOver)||(F_Life_Clear))
							{
								F_LifeOver = 0;
								F_Life_Clear = 0; 
								
//								EEPROM_Minutes = 0;
//								EEPROM_Hours = 0;
//								EEPROM_Days = 0;
								Life_Clear();
								F_EEPROMLife = 1;

																			
								Beep_Count = 0;
								F_Beautiful_1short = 1;						
								
		

								
							}
							else
							{
								F_Life_Clear = 1;
								Beep_Count = 0;
								F_Beautiful_1short = 1;		
								
							}
						}				
						
					}
					
					if(key_value_temp == 0x05)
					{//POWER按键 + SPEED按键	
						KEYFlag1 =0;
						KEYFlag4 =0;

						if((Second60S_PowerON <= 60)&&(!F_POWERON))
						{
							Step_Customer = 0;
							F_Customer_Test = 0;
							BuzCall(1,20,10);						//1短音
							
							
							F_POWERON = 1;
							FANMode = 1;
							RPM_Set = 0;	
//							F_MotorON = 1;
							
							F_Sleep = 0;
							F_Sleep_5S = 0;						
							
						}						

					}						
					
					
				}					
				
			
			}

			else
			{//不相同重新取值
				keypresscount = 0;
				key_value_temp_old	= key_value_temp;
				
			}

		}

	}
}





