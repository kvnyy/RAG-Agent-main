/*************************************************
Copyright: chipsun 2020
File name: tds_drv.c
Author: 
Version: V00
Description:将采集到的TDS的AD值转化数值

Others:
Log:20200611 初版
*************************************************/
/*include system-------------------------------*/
#include "..\USER_APP\inc\app_tds_capture.h"

/*------------const value----------------------*/
// ***************************************************************************
// AdcValueList_TDS[]表格	: AD值表,10bit AD
// TdsValueList[]表格		: TDS值表
// AdcValueList_TDS[]与TdsValueList[]一一对应
code const uint16_t AdcValueList_TDS[] =  \
{
  0,    5,    11,    15,    17,    30,    46,    62,    76,    97,   
110,  125,   137,   148,   163,   174,   184,   196,   206,   219,
229,  245,   266,   284,   296,   306,   343,   360,   396,   441,
471,  488,   513,   542,   568,   603,   624,   653,   689,   724,
756,  799,   805,   816
};

code const uint16_t TdsValueList[] =    \
{
   0,   2,     4,     5,     6,    11,    16,    22,    28,    36,
  42,  49,    54,    59,    66,    71,    78,    84,    90,    98,
 104, 113,   126,   140,   148,   162,   187,   202,   250,   292,
 331, 355,   398,   455,   524,   611,   672,   779,   957,  1170,
1466,2052,  2175,  2359
};

// ***************************************************************************
// 温度补偿系数表,温度单位:1℃,以下表格存放0-59℃的系数
code const uint8_t TemperatureCompensateRate[] =  \
{
//+0    +1      +2      +3      +4      +5      +6      +7      +8      +9
  176,  175,    170,    165,    160,    156,    152,    148,    144,    140,  //+0
  137,  134,    131,    128,    125,    122,    120,    117,    114,    112,  //+10
  110,  108,    105,    103,    101,     99,     98,     96,     94,     92,   //+20
   91,   89,     87,     86,     84,     83,     82,     80,     79,     78,   //+30
   77,   75,     74,     73,     72,     71,     70,     69,     68,     67,   //+40
   66,   65,     64,     63,     62,     61,     60,     60,     59,     58   //+50
};

// ***************************************************************************
// NTC温度表
code const uint16_t NTC_ResList[] =   \
{
//+0    +1      +2      +3      +4      +5      +6      +7      +8      +9
28050,  26846,  25700,  24610,  23573,  22585,  21644,  20747,  19893,  19079,  //+0
18303,  17562,  16856,  16182,  15539,  14925,  14339,  13779,  13243,  12732,  //+10
12243,  11776,  11329,  10901,  10492,  10100,  9732,   9380,   9042,   8719,   //+20
8408,   8111,   7825,   7551,   7288,   7035,   6793,   6560,   6336,   6122,   //+30
5915,   5717,   5526,   5343,   5166,   4996,   4833,   4676,   4525,   4379,   //+40
4239,   4104,   3974,   3849,   3728,   3612,   3500,   3392,   3288,   3187,   //+50
3090,   2997,   2907,   2820,   2736,   2654,   2576,   2500,   2427,   2357,   //+60
2289,   2223,   2159,   2097,   2038,   1980,   1925,   1871,   1819,   1769,   //+70
1720,   1673,   1627,   1583,   1540,   1498,   1458,   1419,   1382,   1345,   //+80
1310,   1276,   1242,   1210,   1179,   1149,   1119,   1091,   1063,   1036    //+90
};

/*-----------------TDS故障状态值------------------------*/
enum{
	c_tdsouterr = 0x01,                  //进水TDS故障
	c_tdsinerr = 0x10                    //出水TDS故障
};


#define REF_RESISTANCE                 10000			// 10K电阻
/***************************************************************************
*             ______           ________
*  VDD |-----|______|---------|________|----|GND
*            REF = 10K    |      NTC
*            NTC_AD-------|

*     RNTC/(REF+RNTC) = NTC_AD/1024;
*     RNTC = REF * NTC_AD / (1024-NTC_AD);
/*********************************************************************************/

/*------------Private define-----------------------------*/

/*------------NCT的AD值限制------------------------------*/
#define NTC_ADC_MAX                     950
#define NTC_ADC_MIN                     230

/*tds的断路和短路阀值*/
#define TDS_ADC_BREAK                   1        //断开的TDS的ADC值，实际是0
#define TDS_ADC_SHORT                   (816+20) //短路的TDS的ADC值（TDS的ADC表的最后一项），实际是949

///*------------进水和出水TDS定义-----------------*/
//#define TDS_IN_NUM                      0
//#define TDS_OUT_NUM                     1

/*------------TDS校准参数值------------------------------*/
#define c_TDSREF			    (2100)				// 默认校准参数值
#define c_TDSREF_MaxLimit	(2000 + 500)	// 校准参数设置的最大值
#define c_TDSREF_MinLimit	(2000 - 500)	// 校准参数设置的最小值

#define TDSDEAL_TIMEBASE_MS  (4)                  //4MS时机 
/*----------Private Variable-----------------------------*/
static xdata uint16_t s_TDSRef_IN = c_TDSREF; //进水TDS值校准参数
static xdata uint16_t s_TDSRef_OUT = c_TDSREF;//出水TDS值校准参数
xdata TDS_Param_t s_TDS_Param[2];             //TDS返回的参数
xdata TDS_Param_t s_TDS_Param_buf[2];         //TDS返回的参数缓存
static xdata uint8_t s_tds_statues = 0;       //返回TDS故障状态

static xdata uint16_t s_tds_adc_buf = 0;      //暂存tds的ADC值
/*----------Private Function-----------------------------*/
uint8_t ADCConverTemperature_fun(uint16_t ADC_Value,uint8_t const channel);
void TemperatureCompensateForTds_fun(uint16_t *de_Temper,uint16_t *de_TDS);
uint16_t GetTdsForAdcValue(uint16_t ADC_Value);
/*
*@description:写入TDS的校准参数值
*@param:channel
 				0:代表进水通道
        1:代表出水通道       
*@param:CheckValue
				写入的校准值
*@return:none
};
*/
void Write_TDS_CheckValue(uint8_t channel, uint16_t CheckValue)
{
	if (channel == 1){
			if ((CheckValue < c_TDSREF_MinLimit) || \
		     (CheckValue > c_TDSREF_MaxLimit)){
							s_TDSRef_OUT = c_TDSREF;
		  }
			else {
							s_TDSRef_OUT = CheckValue;
			}					
	}
	else {
					if ((CheckValue < c_TDSREF_MinLimit) || \
		     (CheckValue > c_TDSREF_MaxLimit)){
								s_TDSRef_IN = c_TDSREF;
		      }
				 else {
								s_TDSRef_IN = CheckValue;
					}	
	}		
}

/*
*@description:读出TDS的校准参数值
*@param:channel 
				0:代表进水通道
        1:代表出水通道
*@return:返回校准参数值
};
*/
uint16_t Get_TDS_CheckValue(uint8_t channel)
{
	if (channel == 1){
		return s_TDSRef_OUT;
	}
	else {
		return s_TDSRef_IN;
	}		
}

/*
*@description:返回TDS值的状态
*@param:none
*@return:TDS模块的状态，用于外部判断TDS是否故障
				typedef enum
				{
					NORMAL	=  0x00U,   
					FAULT		=  0x01U   	
				}TDS_FaultStatus_t;
*/
TDS_FaultStatus_t Get_TDS_Statues(uint8_t channel)
{
	if (channel == 1){
		if (s_tds_statues & c_tdsouterr){
			return FAULT;
		}
		else {
			return NORMAL;
		}			
	}
	else {
		if (s_tds_statues & c_tdsinerr){
			return FAULT;			
		}
		else {
			return NORMAL;
		}
	}
}

/*
*@description:返回TDS的各个参数值,进水和出水TDS值，进水和出水温度值
*@param:channel 
				0:代表进水通道
        1:代表出水通道
*@return:需要的TDS参数值
*/
TDS_Param_t Get_TDS_Parameters (uint8_t channel)
{
	 if (channel == 1){
		if (s_tds_statues & c_tdsouterr){
			s_TDS_Param[1].Temperature = 25;
		}		
	}
	else {
		if (s_tds_statues & c_tdsinerr){
			s_TDS_Param[0].Temperature = 25;			
		}
	 }
	return s_TDS_Param[channel];
}

/*
*@description:TDS值的处理函数
*@param:
*@return:
};
*/
void TDS_Capture_Mainloop(void)
{
	uint32_t tds_AdcValue;
	uint16_t de_TDSTemp;
	uint16_t de_temperatureADC;
//	if (TimeDly_ms(&s_TDSDeal_TimeDly,TDSDEAL_TIMEBASE_MS) == 1){
// ***************************************************************************
// AD值换算成对应的温度值
	  de_temperatureADC = Get_Temperature_10bitAD(1);
		s_tds_statues = 0;
    s_tds_statues |= ADCConverTemperature_fun(de_temperatureADC,1);
		de_TDSTemp = s_TDS_Param_buf[1].Temperature / 10;
		s_TDS_Param[1].Temperature = (uint8_t)de_TDSTemp;
#ifdef TDS_IN_EN 
    de_temperatureADC = Get_Temperature_10bitAD(0);	
		s_tds_statues	|= ADCConverTemperature_fun(de_temperatureADC,0);
		de_TDSTemp = s_TDS_Param_buf[0].Temperature / 10;
		s_TDS_Param[0].Temperature = (uint8_t)de_TDSTemp;
#endif
// ***************************************************************************
// TDS值处理	
    s_TDS_Param_buf[1].TDS_Value = Get_TDS_10bitAD_20us(1);	
		s_tds_adc_buf = s_TDS_Param_buf[1].TDS_Value;

		tds_AdcValue = (uint32_t)s_TDS_Param_buf[1].TDS_Value * s_TDSRef_OUT / 2000; 
		
		de_TDSTemp = (uint32_t)tds_AdcValue;
		
		if (!(s_tds_statues & c_tdsouterr)){
			s_TDS_Param_buf[1].TDS_Value = GetTdsForAdcValue(de_TDSTemp);	// 将AD值转化成TDS值(未进行温度校准)           
			TemperatureCompensateForTds_fun(&s_TDS_Param_buf[1].Temperature,&s_TDS_Param_buf[1].TDS_Value);	// TDS温度补偿
			s_TDS_Param[1].TDS_Value = s_TDS_Param_buf[1].TDS_Value;
		}
//		if (g_TDSErrChk_en & C_TDSOUT_ERREN)
//		{//一定要在制水状态下检测，不然上电会误报
//			/*tds短路和短路的判断*/
//			if((s_tds_adc_buf <= TDS_ADC_BREAK) || (s_tds_adc_buf >= TDS_ADC_SHORT))
//			{//纯水TDS故障
//				s_tds_statues |= c_tdsouterr;
//			}	
//      g_TDSErrChk_en &= ~C_TDSOUT_ERREN;			
//		}
		
#ifdef TDS_IN_EN		
    s_TDS_Param_buf[0].TDS_Value = Get_TDS_10bitAD_20us(0);	
		s_tds_adc_buf = s_TDS_Param_buf[0].TDS_Value;
		
		tds_AdcValue = (uint32_t)s_TDS_Param_buf[0].TDS_Value * s_TDSRef_IN / 2000; 
		
		de_TDSTemp = (uint32_t)tds_AdcValue;
		
		if (!(s_tds_statues & c_tdsinerr)){
			s_TDS_Param_buf[0].TDS_Value = GetTdsForAdcValue(de_TDSTemp);	// 将AD值转化成TDS值(未进行温度校准)           
			TemperatureCompensateForTds_fun(&s_TDS_Param_buf[0].Temperature,&s_TDS_Param_buf[0].TDS_Value);	// TDS温度补偿
			s_TDS_Param[0].TDS_Value = s_TDS_Param_buf[0].TDS_Value;
		}
		
//		if (g_TDSErrChk_en & C_TDSIN_ERREN)
//		{//一定要在制水状态下检测，不然上电会误报
//			/*tds短路和短路的判断*/
//			if((s_tds_adc_buf <= TDS_ADC_BREAK) || (s_tds_adc_buf >= TDS_ADC_SHORT))
//			{//原水TDS故障
//				s_tds_statues |= c_tdsinerr;
//			}
//      g_TDSErrChk_en &= ~C_TDSIN_ERREN;			
//		}			
#endif	
//	}
}

/*
*@description:温度的AD值转化为温度值
*@param:ADC_Value 温度的AD值
*@param:channel
				0:进水的温度AD值
				1:出水的温度AD值
*@return:TDS值的故障状态
};
*/
uint8_t ADCConverTemperature_fun(uint16_t ADC_Value,uint8_t const channel)
{
	  uint8_t xAxis = 0;
    uint8_t yAxis = 0;
    uint8_t zAxis = 0;
    uint32_t Res = 0;
    uint32_t Temp = 0;
    uint16_t *pNTC_Res;
	
	  if ((ADC_Value < NTC_ADC_MIN) || (ADC_Value > NTC_ADC_MAX))
    {
			 if (channel == 1){
				 return 0x01;
			 }
			 else {
				 return 0x10;
			 }
    }
		
		Temp = (uint32_t)REF_RESISTANCE * ADC_Value / (1024-ADC_Value);
		
		/*---------------------短路或断路判定------------------*/
    if ((Temp > NTC_ResList[0]) || (Temp < NTC_ResList[99]))
    {
			if (channel == 1){
        return 0x01;
			}
			else {
				return 0x10;
			}
    }
    Res = (uint16_t)Temp;
		
	  /*----------查询电阻值所在的区间----------------------*/
		pNTC_Res = (uint16_t *)&NTC_ResList[0];
		for (; xAxis<9; xAxis++)
    {
        if ((Res <= pNTC_Res[0]) && (Res > pNTC_Res[10]))
        {
            break;
        }
        pNTC_Res += 10;
    }
		
		for (; yAxis<9; yAxis++)
    {
        if ((Res <= pNTC_Res[0]) && (Res > pNTC_Res[1]))
        {
            break;
        }
        pNTC_Res++;
    }
		
		/*---------在对应区间内10等分获取较为精确的刻度-------*/
		Res = pNTC_Res[0] - Res;
		zAxis = Res * 10 / (pNTC_Res[0] - pNTC_Res[1]);
   
		
		s_TDS_Param_buf[channel].Temperature = xAxis * 100 + yAxis * 10 + zAxis;

		
    return 0;		
}


/*
*@description:TDS的AD值转化为TDS值
*@param:ADC_Value
*@return:TDS值，未经过校准的
};
*/
static uint16_t GetTdsForAdcValue(uint16_t ADC_Value)
{
    static uint8_t const amount = sizeof(AdcValueList_TDS)/2;

    uint16_t TDS_Dif;
    uint8_t Index;
    uint8_t lastIndex = 0;

    for (Index=0; Index<amount; Index++)
    {
        if (ADC_Value <= AdcValueList_TDS[Index])
        {
            break;
        }
    }

    if ((Index==amount) || (Index == 0))
    {
        if (Index != 0)
        {
            Index = amount-1;
        }
        return(TdsValueList[Index]);
    }
    else
    {
        lastIndex = Index - 1;
        TDS_Dif = (ADC_Value - AdcValueList_TDS[lastIndex])          \
                    * (TdsValueList[Index] - TdsValueList[lastIndex]) \
                    / (AdcValueList_TDS[Index] - AdcValueList_TDS[lastIndex]);

        return (TdsValueList[lastIndex] + TDS_Dif);
    }
}

/*
*@description:TDS值温度补偿
*@param:温度值，TDS值
*@return:温度补偿后的TDS值，未经过校准的
};
*/
static void TemperatureCompensateForTds_fun(uint16_t *de_Temper,uint16_t *de_TDS)
{
    uint32_t tmp;
    uint8_t factor;

    if (*de_Temper >= 590)				// 如果温度大于59℃,则按59的系数
    {
        factor = TemperatureCompensateRate[59];
    }
    else
    {
        factor = TemperatureCompensateRate[*de_Temper/10];
    }

    tmp = (uint32_t)*de_TDS * factor / 100;
    *de_TDS = tmp;
}










