//*********************************************************************************************************************************************	
// File   :  HUMI.C
// Author :  Chen Jia Sheng
//        :  Xiamen Chipsun
//*********************************************************************************************************************************************	
#include "User_HAL/User_HAL_H/00_User_HAL.h"
#include "User_APP/User_APP_H/00_User_APP.h"
//*********************************************************************************************************************************************	
#if HUMI_EN
//*********************************************************************************************************************************************	
idata unsigned char PULSE_TIME;						//脉冲时间计数器   在4K定时中断里计数
xdata unsigned char Humidata ;						//湿度
xdata unsigned char HUMITimes=0;					//AD采样次数
xdata unsigned int  HUMI_AD_Valve=0;			//16次湿敏AD累加
xdata unsigned char Temp_Low;							//当前温度区间的最小温度
xdata unsigned char TempArea;							//温度区间
xdata unsigned int  HARU1 = 30;						//湿度的中级指数门槛值
xdata unsigned int  HARU2 = 60;						//湿度的高级指数门槛值

//*********************************************************************************************************************************************	
bit F_HUM_AD;															//允许采集湿度AD值旗标
bit F_HUMI_Start;													//开始采集湿度AD值旗标
bit F_First_HUMI;													//首次采集湿度AD值旗标  做特殊处理

//*********************************************************************************************************************************************	
//湿度与温度的AD对应表             湿度百分比  20%  25%   30%   35%   40%   45%   50%   55%  60%   65%   70%   75%    80%  85%   90%	     			       
const unsigned int code HUMIDATA_47K[135] ={	 45,  192,   621, 1505, 3536, 6891,11601,16471,25825,33480,40987,46669,52126,56003,58838,
																							 85,  340,   986, 2129, 5021, 9140,15525,23334,31774,40002,46458,51336,55790,58669,60752,
																							159,  610,  1577, 3637, 7294,12996,21082,29335,38277,45972,51030,55200,58447,60395,61975,
																							284,  1011, 2617, 5631,10732,16471,26784,35404,44191,48891,54420,57681,60007,61603,62758,
																							517,  1668, 4157, 8876,15643,24253,33191,41624,48891,54038,57040,59348,61260,62351,63273,
																							881,  2942, 6596,12470,21752,31113,39489,46669,52833,56516,59007,60752,62100,62989,63613,
																						 1467,  4419, 9778,17402,28626,37563,45177,50494,55952,58669,60597,61726,62758,63377,63903,
																						 2403,  6891,14065,24253,34686,42780,49704,55003,57996,60159,61603,62478,63234,63639,64103,
																						 3914, 10033,19013,29335,39898,47387,53097,57040,59508,61235,62313,62989,63561,63903,64263
																					 };

//*********************************************************************************************************************************************	
//  波形采集  中断4K调用  	
//*********************************************************************************************************************************************																							 
void HUMI_Pulse()
{	
	PULSE_TIME++;
	if(PULSE_TIME>3) 
	{ //1MS
		PULSE_TIME = 0;
	#if  DUST_EN 		
		Get_Dust_PWM();
	#endif
		
	#if _74HC164_EN
		Send164Data();
	#endif	
	}

	
	if(PULSE_TIME<2) 		
	{
		IO_HumiPulse1=0;	//脉冲0-->4 500us
		IO_HumiPulse0=1;
	}			
	else if(PULSE_TIME<=3) 
	{
		IO_HumiPulse1=1;	//脉冲4-->8,8变为0 500us
		IO_HumiPulse0=0;
	}																					 
}																					 
//*********************************************************************************************************************************************	
//  初始化  	
//*********************************************************************************************************************************************																				
//void Initial_HUMI(void)
//{																					
//	HUMI_MON();
//	HUMI_UR();		
//	
//}

//*********************************************************************************************************************************************	
//     	
//*********************************************************************************************************************************************	
unsigned char Humical_47K(unsigned char i,unsigned int HUMIData_ADD,unsigned int HUMIDATA_L,unsigned int HUMIDATA_H)
{//计算特定温度下的湿度值  i为数组序号（从1开始）HUMIData_ADD为采样值  HUMIDATA_H 和 HUMIDATA_L 区间
	//X=(HUMIData_ADD-HUMIDATA_L)*5/(HUMIDATA_H - HUMIDATA_L)
	unsigned char humi_temp;
	unsigned int  temp,temp1;
	temp = HUMIDATA_H - HUMIDATA_L;
	temp1 = temp/2;
	
	humi_temp = i*5+15;
	//即需要加0.5
	humi_temp += ((HUMIData_ADD-HUMIDATA_L) * 5+temp1)/temp;
	return humi_temp;	
}

//*********************************************************************************************************************************************	
//		Humical_2(5,AirTemperature,Humidata1,Humidata2)
//*********************************************************************************************************************************************	
unsigned char Humical_2(unsigned char humi_1h,unsigned char humi_2l)
{//T_low 为温度区间下限  T_now为当前温度  humi_1h为温度在T_low时计算出的湿度值  humi_2l为温度在T_low+5时计算出的湿度值
//当前湿度值humi_temp 
	unsigned char humi_temp;
	humi_temp = humi_1h - (humi_1h - humi_2l)* (AirTemperature-Temp_Low) / 5;	
	return humi_temp;
}

//*********************************************************************************************************************************************	
//	Humidata_Order数组序号	
//*********************************************************************************************************************************************	
unsigned char HUMI_Table1(unsigned char Humidata_Order)
{
		unsigned char i,Humidata1;
		unsigned int  DEC_Valve,ADD_Valve;
	
		DEC_Valve = (HUMIDATA_47K[Humidata_Order+1]-HUMIDATA_47K[Humidata_Order])/10;
		ADD_Valve = (HUMIDATA_47K[Humidata_Order+14]-HUMIDATA_47K[Humidata_Order+13])/10;
	
		if(HUMI_AD_Valve<HUMIDATA_47K[Humidata_Order]-DEC_Valve)
		{
//			Humidata1=19;		
			DEC_Valve = HUMIDATA_47K[Humidata_Order]/20+1;
			Humidata1 = ADD_Valve/DEC_Valve;
			
		}
		else if(HUMI_AD_Valve<=HUMIDATA_47K[Humidata_Order])
		{
			Humidata1=20;	
		}
		else if(HUMI_AD_Valve>HUMIDATA_47K[Humidata_Order+14]+ADD_Valve)
		{
//			Humidata1=91;	
			DEC_Valve = (65536 - HUMIDATA_47K[Humidata_Order+14])/10+1;
			Humidata1 = 90+(ADD_Valve -HUMIDATA_47K[Humidata_Order+14])/DEC_Valve;			
			
		}
		else if(HUMI_AD_Valve>=HUMIDATA_47K[Humidata_Order+14])
		{
			Humidata1=90;
		}					
		else
		{							
			for(i=1;i<15;i++)
			{
				if(HUMI_AD_Valve<=HUMIDATA_47K[Humidata_Order+i])
				{
					Humidata1 = Humical_47K(i,HUMI_AD_Valve,HUMIDATA_47K[Humidata_Order+i-1],HUMIDATA_47K[Humidata_Order+i]);								
					break;
				}						
			}
		}
		return(Humidata1);
}

//*********************************************************************************************************************************************	
//		
//*********************************************************************************************************************************************	
void HUMI_Table_47K(void)
{
	unsigned char Humidata1,Humidata2,Humidata_Order1;

	Humidata_Order1 = TempArea*15;
	if(TempArea==0)
	{
		Humidata = HUMI_Table1(0);
	}
	else	if(TempArea>=9)
	{
		Humidata = HUMI_Table1(120);
	}
	else
	{
			
		Humidata1 = HUMI_Table1(Humidata_Order1-15);
		
		Humidata2 = HUMI_Table1(Humidata_Order1);
						
		Humidata = Humical_2(Humidata1,Humidata2);			
	}	
}

//*********************************************************************************************************************************************	
//获取湿度，因启动转换在中断，故需要再主程序时查询结果
//但是允许转换的时间节点为10ms,故特殊处理如下
//*********************************************************************************************************************************************	
void get_HUMID()
{
	unsigned int  AD_Buffer;

	if(F_HUMI_Start)
	{ //每次AD结果只执行一次
		F_HUMI_Start = 0;	
		while((ADM & 0x20) != 0x20);
	
		ADM &= 0xdf;
		AD_Buffer = ADB;
		AD_Buffer = (AD_Buffer << 4) + (ADR & 0x0F);
			
		HUMI_AD_Valve +=	AD_Buffer;
		HUMITimes++;

		if(F_First_HUMI)
		{
			F_First_HUMI = 0;
			HUMITimes = 16;
			HUMI_AD_Valve =(HUMI_AD_Valve<<4);
		}

		if(HUMITimes>15)
		{ //16次进来一次，查表查湿度
			HUMITimes = 0;
			
			TempArea = AirTemperature/5;
			Temp_Low = TempArea*5;		
			HUMI_Table_47K();
			HUMI_AD_Valve = 0;
		
		}

	}
}

//*********************************************************************************************************************************************	
//放1s秒旗标里
//*********************************************************************************************************************************************	
void StarHUMIAD()
{
//会运行到这里说明别的AD已经处理完毕,10ms内不会再处理别的AD		
//先选择通道但是不启动转换；在正确的时间节点启动（中断处）。此时软件上禁止其他AD启动		
	ADM &= 0xe0;
	ADM |= HUMICHANNEL;	

	F_HUM_AD=1;

}

#endif



