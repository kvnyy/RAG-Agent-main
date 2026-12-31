//*********************************************************************************************************************************************	
// FileName  : .c
// Project   : 
// Author    : Chen Jia Sheng
//*********************************************************************************************************************************************	
#include "User_HAL/User_HAL_H/00_User_HAL.h"
#include "User_APP/User_APP_H/00_User_APP.h"
//*********************************************************************************************************************************************	
//idata uint8_t PAGECount;

//*********************************************************************************************************************************************
xdata unsigned char RemainLife;
xdata unsigned char UV_RE_Life;
xdata unsigned char Second;
xdata unsigned char Minute;
//xdata unsigned char EEPROM_Days;
//xdata unsigned char EEPROM_Hours;
//xdata unsigned char EEPROM_Minutes;
xdata unsigned char Second_UV;
xdata unsigned char EEPROM_Minutes_UV;		
xdata unsigned char EEPROM_Hours_UV;
xdata unsigned char EEPROM_Days_UV;

//*********************************************************************************************************************************************	
bit F_Cal_Life;
//bit F_EEPROMLife;							//EEPROM存储旗标
bit F_TianRui_Test;							//天瑞厂测旗标
bit F_1Hour;
bit F_LifeNear;
//bit F_LifeOver;
//bit F_EEPROM_ERR;
//bit F_Read_OK;

bit F_Aion;

#if (BLDC_EN	== 0)
bit F_MotorON;	
#endif


//*********************************************************************************************************************************************	
//寿命计时累计计算
//*********************************************************************************************************************************************	
void Life_Cal()
{
//debug	 每秒存储一次数据
	EEPROM_Minutes +=10;
#if RFID_EN		
	if(F_RFID_Find)
	{
		F_RFID_Find = 0;					//让RFID卡能进行读写,寿命在RFID卡里
		F_EE_RFID = 1;
		
	}		
#elif	(RFID_EN ==0)
	
	F_EEPROMLife = 1;				//需要存储EEPROM
#endif

	if(EEPROM_Minutes>=60)
	{
		EEPROM_Minutes =0;
		EEPROM_Hours++;
		
		if(EEPROM_Hours>=24)
		{
			EEPROM_Hours=0;
			EEPROM_Days++;
			
		}	
	}	
//debug	 Over	
	
//*********************************************************************************************************************************************	
//马达正在工作
	if(F_MotorON)
	{ //注意，平时不清0，因需要累计；上电记得清0
		Second++;		
		
	#if F_Life_ACC		
		if(Second>=5)
		{
			Second = 0;
			Minute++;
			if(Minute>=2)
			{
				Minute = 0;

	//*********************************************************************************************************************************************
	//寿命时间计算		
				EEPROM_Minutes +=10;
			#if RFID_EN		
				if(F_RFID_Find)
				{
					F_RFID_Find = 0;					//让RFID卡能进行读写
					F_EE_RFID = 1;
					
				}		
			#elif	
				
				F_EEPROMLife = 1;				//需要存储EEPROM,寿命在RFID卡里
			#endif
		
				if(EEPROM_Minutes>=60)
				{
					EEPROM_Minutes =0;
					EEPROM_Hours++;
					
					if(EEPROM_Hours>=24)
					{
						EEPROM_Hours=0;
						EEPROM_Days++;
						
					}	
				}
			
				
			}
			
		}
	#else 
		if(Second>=60)	
		{
			Second = 0;
			
			Minute++;
			if(Minute>=10)
			{
				Minute = 0;

	//*********************************************************************************************************************************************
	//寿命时间计算		
				EEPROM_Minutes +=10;
			#if RFID_EN		
				if(F_RFID_Find)
				{
					F_RFID_Find = 0;					//让RFID卡能进行读写,寿命在RFID卡里
					F_EE_RFID = 1;
					
				}		
			#elif	(RFID_EN ==0)
				
				F_EEPROMLife = 1;				//需要存储EEPROM
			#endif
		
				if(EEPROM_Minutes>=60)
				{
					EEPROM_Minutes =0;
					EEPROM_Hours++;
					
					if(EEPROM_Hours>=24)
					{
						EEPROM_Hours=0;
						EEPROM_Days++;
						
					}	
				}
			
				
			}
			
		}

	#endif
		
		
	}	
//*********************************************************************************************************************************************	
//UV正在工作  UV寿命计算
	if(F_Aion)
	{
		Second_UV++;

		if(Second_UV>=60)	
		{
			Second_UV = 0;
			EEPROM_Minutes_UV++;
			if(EEPROM_Minutes_UV>=60)
			{
				EEPROM_Minutes_UV = 0;
				EEPROM_Hours_UV++;
				if(EEPROM_Hours_UV>=24)
				{
					EEPROM_Hours_UV=0;
					EEPROM_Days_UV++;
					
				}					
				
			}

		}			
		
		
		
	}	
}
//*********************************************************************************************************************************************	
//已经使用的寿命小时
//*********************************************************************************************************************************************	
void LifeHoursCal()
{
	unsigned int temp;
	unsigned long   temp1,temp2,temp3;	
//*********************************************************************************************************************************************	
	Life_Cal();
	
//*********************************************************************************************************************************************		
	temp = (unsigned int)EEPROM_Days * 24+ EEPROM_Hours;	
	if(temp>=Life_Hours)
	{
		F_LifeOver = 1;			//寿命到
		
	}

//*********************************************************************************************************************************************	
//计算百分比 EEPROM_Minutes EEPROM_Hours  EEPROM_Days	总时间：4320小时 259200分钟
	temp3 = EEPROM_Days;
	temp1 = temp3*1440;
	
	temp3 = EEPROM_Hours;
	temp2 = temp3*60;	
	
	temp1 = EEPROM_Minutes +temp2 + temp1;
	temp2 = temp1/Life_Bai1_Minute;
	if(temp2>=100)
	{
		RemainLife = 0;
		F_LifeOver = 1;			//寿命到
	}
	else
	{
		RemainLife = 100-temp2;
		if(RemainLife<=5)
		{
			F_LifeOver = 1;			//寿命到
		}
		else
		{
			F_LifeOver = 0;			//寿命没到
			
		}
	}
//*********************************************************************************************************************************************		
//计算百分比   UV总时间：1000小时 60000分钟
	temp3 =EEPROM_Days_UV;
	temp1 = temp3*1440;
	
	temp3 = EEPROM_Hours_UV;
	temp2 = temp3*60;
	
	
	temp1 = EEPROM_Minutes_UV +temp2 + temp1;
	temp2 = temp1/600;
	if(temp2>=100)
	{
		UV_RE_Life = 0;
	}
	else
	{
		UV_RE_Life = 100-temp2;
	}

}


//*********************************************************************************************************************************************	
// 上电读取数据
//*********************************************************************************************************************************************	
void PowerON_ReadISP()
{
	
//*********************************************************************************************************************************************		
//读取数据	
	Read_ISP_Data(L_ISP_ADDR0);
	


}

