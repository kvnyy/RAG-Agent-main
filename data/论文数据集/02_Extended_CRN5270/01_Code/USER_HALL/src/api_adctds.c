/*
* @file api_adctds.c 
* @brief 包含单片机AD的一些初始化和配置
* @version V1.0
* @author 
* @date 20200619
*/
/*include--------------------------------------------------*/
#include "..\USER_HALL\inc\api_adctds.h"
#include "..\USER_APP\inc\app_work_statues.h"

/*Private define----------------------------------------------------------*/

#define ADCDEAL_TIMEBASE_MS  (10)                  //4MS时机                 
#define	c_AD_SAMPLE_MAX			8					            //采样8次，这个参数不用改动，防止AD值累加平均出错
#define	c_AD_SHIFT				3					              //右移3次平均

/*ADC通道-----------------------------------------------------------------*/
enum{
	WaterChk				=	0u,	// 漏水AD
	TDSTemperOut,					// TDS探头温度 OUT
	TDSAdOut,							// TDS探头温度 OUT
#ifdef TDS_IN_EN	
	TDSTemperIN	,					// TDS探头温度 IN		
	TDSAdIN,							// TDS探头温度 IN
#endif	
	AD_Array_Max,					// AD数组的最大成员数
};

#define WATERLEAK_CHN  35U       //漏水AD通道35
#define TDSTEMPOUT_CHN 36u       //TDS探头温度 OUT通道36  
#define TDSOUT_CHN     25u       //TDS值 OUT通道2
#define TDSTEMPIN_CHN  11u      //TDS探头温度 OUT通道20   
#define TDSIN_CHN      6u      //TDS值 OUT通道2


/*ADC的参数缓存-----------------------------------------------------------*/
typedef struct
{
	uint8_t	ChkSpaceT;				      // 采集AD的间隔时间
	uint16_t	Temp[8];				        // 采集的数组
	uint8_t	Addr;					          // 采集的第几个数
	uint16_t	Mid;  					        // 数组的中间值
}ADData_TypeDef;

/*globle variable---------------------------------------------------------*/
xdata uint8_t g_TDSErrChk_en = C_TDSERR_CHKNONE; //tds故障检测使能变量

/*Private Variable--------------------------------------------------------*/
//static xdata TimeDly_t s_ADCDeal_TimeDly;                            //
static xdata ADData_TypeDef d_AD[AD_Array_Max];
static xdata uint8_t s_ADCSCAN_Step = 0;									           // AD扫描通道

/*Function define---------------------------------------------------------*/
void ADC_channel_EN_fun(uint8_t adc_clkdiv,uint8_t adc_ch);
uint16_t Sort(uint16_t Sort[],uint8_t de_size);
void ADC_Delay_us(uint16_t us);	

/**
*@ Description:ADC采集过程中的延时函数
* @param req - 延时us
*        uint us：1--2.38us@12MHz;10-11.8us@12MHz;100-106us@12MHz;1000-1.045ms								
* @param ind -
* @return none
*/
void ADC_Delay_us(uint16_t us)
{
	for (; us > 0; us--)
	{	
		WDT_CTRL = 0x07;           //清看门狗
	}		
}

/**
*@ Description:ADC通道选择切换
* @param req - adc_clkdiv adc时钟分频
							 0:8MHZ
               1:6MHZ
               2:4MHZ
               3:3MHZ
* @param ind - adc通道0~43
* @return none
*/
void ADC_channel_EN_fun(uint8_t adc_clkdiv,uint8_t adc_ch)
{
	ADC_ADCK_SET(adc_clkdiv);
	ADC_ADDR_SET(adc_ch);
}

/**
*@ Description:Get_WaterLeak_12bitAD:主函数4ms循环扫描程序
* @param req - none
* @param ind - none.
* @return 漏水的AD值
*/
uint16_t Get_WaterLeak_12bitAD(void)
{
	return d_AD[WaterChk].Mid;        //返回漏水保护的AD值
}

/**
*@ Description:Get_Temperature_10bitAD:主函数4ms循环扫描程序
* @param req - channel
               0:返回进水TDS值温度AD值
							 1:返回出水TDS值温度AD值
* @param ind - none.
* @return none
*/
uint16_t Get_Temperature_10bitAD(uint8_t channel)
{
	if (channel == 0){
		return d_AD[TDSTemperIN].Mid;
	}
	else {
		return d_AD[TDSTemperOut].Mid;
	}
}

/**
*@ Description:Get_Temperature_10bitAD:主函数4ms循环扫描程序
* @param req - channel
               0:返回进水TDS值AD值
							 1:返回出水TDS值AD值
* @param ind - none.
* @return none
*/
uint16_t Get_TDS_10bitAD_20us(uint8_t channel)
{
	if (channel == 0){
		return d_AD[TDSAdIN].Mid;
	}
	else {
		return d_AD[TDSAdOut].Mid;
	}	
}


/**
*@ Description:TDS_ad_scan_mainloop:主函数4ms循环扫描程序
* @param req - none
* @param ind - none.
* @return none
*/
void TDS_ad_scan_mainloop(void)
{
	xdata uint16_t de_AdTemp;
  /*漏水保护通道采集-----------------------------*/		
		if (s_ADCSCAN_Step == WaterChk){
			if (d_AD[WaterChk].Addr < c_AD_SAMPLE_MAX){
				d_AD[WaterChk].ChkSpaceT++;
				if (d_AD[WaterChk].ChkSpaceT > 3){
					d_AD[WaterChk].ChkSpaceT = 0;
					ADC_channel_EN_fun(2,WATERLEAK_CHN);
										
					PWATERVCC_H;
					/*5us*/
					ADC_Delay_us(2);
					
					/*AD采集完成用时18us*/
					ADC_SCAN_EN;           //开启ADC扫描
					while(!(IRCON1&0x10)); //
					ADC_INT_FLAG_CLR;
					
					PWATERVCC_L;
										
					de_AdTemp = (uint16_t)(ADC_RDATAH&0x0F);
					de_AdTemp <<= 8;
					de_AdTemp += (uint16_t)ADC_RDATAL;
					
					d_AD[WaterChk].Temp[d_AD[WaterChk].Addr++] = de_AdTemp;				// 读取AD值 12Bit
				}
			}
			else{
				d_AD[WaterChk].Mid = Sort(d_AD[WaterChk].Temp,c_AD_SAMPLE_MAX);	
				d_AD[WaterChk].Addr = 0;
			}
		}
		/*TDSOUT 温度采集-------------------------------*/
		else if (s_ADCSCAN_Step == TDSTemperOut){
			if (d_AD[TDSTemperOut].Addr < c_AD_SAMPLE_MAX){
				d_AD[TDSTemperOut].ChkSpaceT++;
				if (d_AD[TDSTemperOut].ChkSpaceT >= 4){
					d_AD[TDSTemperOut].ChkSpaceT = 0;
					
					ADC_channel_EN_fun(2,TDSTEMPOUT_CHN);
					
					ADC_SCAN_EN;           //开启ADC扫描
					while(!(IRCON1&0x10));
					ADC_INT_FLAG_CLR;					
					
					de_AdTemp = (uint16_t)(ADC_RDATAH&0x0F);
					de_AdTemp <<= 8;
					de_AdTemp += (uint16_t)ADC_RDATAL;
					de_AdTemp >>= 2;
					
					d_AD[TDSTemperOut].Temp[d_AD[TDSTemperOut].Addr++] = de_AdTemp;				// 读取AD值 12Bit
				}
			}
			else{
					d_AD[TDSTemperOut].Mid = Sort(d_AD[TDSTemperOut].Temp,c_AD_SAMPLE_MAX);
					d_AD[TDSTemperOut].Addr = 0;					
			}
		}
		/*TDSOUT TDSAD采集*/
		else if (s_ADCSCAN_Step == TDSAdOut){
			if ((g_State_Work == C_WorkState_FClrWarn) || (g_State_Work == C_WorkState_Water)){
				g_TDSErrChk_en |= C_TDSOUT_ERREN;
				if (d_AD[TDSAdOut].Addr < c_AD_SAMPLE_MAX){
					d_AD[TDSAdOut].ChkSpaceT++;
					if (d_AD[TDSAdOut].ChkSpaceT >= 4){
						d_AD[TDSAdOut].ChkSpaceT = 0;
						
						ADC_channel_EN_fun(2,TDSOUT_CHN);
						
						EA = 0;                      //关总中断；
						/*正传放电电压时间20us*/
						PTDSOUTVCC_H;
						PTDSOUTGND_L;
						ADC_channel_EN_fun(2,TDSOUT_CHN);
						ADC_Delay_us(10);
						
						/*反转放电到采集结束20us*/
						PTDSOUTVCC_L;
						PTDSOUTGND_H;	
						ADC_channel_EN_fun(2,TDSOUT_CHN);
						ADC_SCAN_EN;                //开启ADC扫描
						while(!(IRCON1&0x10));
						ADC_INT_FLAG_CLR;	
						
						PTDSOUTGND_L;
						EA = 1;                     //开总中断；
					
						de_AdTemp = (uint16_t)(ADC_RDATAH&0x0F);
						de_AdTemp <<= 8;
						de_AdTemp += (uint16_t)ADC_RDATAL;
						de_AdTemp >>= 2;

						d_AD[TDSAdOut].Temp[d_AD[TDSAdOut].Addr++] = de_AdTemp;				// 读取AD值 10Bit
					}
				}
			else {
						d_AD[TDSAdOut].Mid = Sort(d_AD[TDSAdOut].Temp,c_AD_SAMPLE_MAX);
						d_AD[TDSAdOut].Addr = 0;				
				}
			}
			else{
				d_AD[TDSAdOut].Addr = 0;
			}
		}
#ifdef TDS_IN_EN			
		/*TDSIN 温度采集-------------------------------*/
		else if (s_ADCSCAN_Step == TDSTemperIN){
			if (d_AD[TDSTemperIN].Addr < c_AD_SAMPLE_MAX){
				d_AD[TDSTemperIN].ChkSpaceT++;
				if (d_AD[TDSTemperIN].ChkSpaceT >= 4){
					d_AD[TDSTemperIN].ChkSpaceT = 0;
					
					ADC_channel_EN_fun(2,TDSTEMPIN_CHN);
					
					ADC_SCAN_EN;           //开启ADC扫描
					while(!(IRCON1&0x10));
					ADC_INT_FLAG_CLR;					
					
					de_AdTemp = (uint16_t)(ADC_RDATAH&0x0F);
					de_AdTemp <<= 8;
					de_AdTemp += (uint16_t)ADC_RDATAL;
					de_AdTemp >>= 2;
					
					d_AD[TDSTemperIN].Temp[d_AD[TDSTemperIN].Addr++] = de_AdTemp;				// 读取AD值 12Bit
				}
			}
			else{
					d_AD[TDSTemperIN].Mid = Sort(d_AD[TDSTemperIN].Temp,c_AD_SAMPLE_MAX);
					d_AD[TDSTemperIN].Addr = 0;					
			}
		}
		/*TDSIN TDSAD采集*/
		else if (s_ADCSCAN_Step == TDSAdIN){
//			if ((g_State_Work == C_WorkState_FClrWarn) || (g_State_Work == C_WorkState_Water)){
				g_TDSErrChk_en |= C_TDSIN_ERREN;
				if (d_AD[TDSAdIN].Addr < c_AD_SAMPLE_MAX){
					d_AD[TDSAdIN].ChkSpaceT++;
					if (d_AD[TDSAdIN].ChkSpaceT >= 4){
						d_AD[TDSAdIN].ChkSpaceT = 0;
						
						ADC_channel_EN_fun(2,TDSIN_CHN);
						
						EA = 0;                      //关总中断；

						PTDSINGND_L;						
						PTDSINVCC_H;
						ADC_channel_EN_fun(2,TDSIN_CHN);
						ADC_Delay_us(10);
						
						PTDSINVCC_L;
						PTDSINGND_H;						
						ADC_channel_EN_fun(2,TDSIN_CHN);
						ADC_SCAN_EN;                //开启ADC扫描
						while(!(IRCON1&0x10));      //
						ADC_INT_FLAG_CLR;	
						
						PTDSINGND_L;
						EA = 1;                     //开总中断；
					
						de_AdTemp = (uint16_t)(ADC_RDATAH&0x0F);
						de_AdTemp <<= 8;
						de_AdTemp += (uint16_t)ADC_RDATAL;
						de_AdTemp >>= 2;

						d_AD[TDSAdIN].Temp[d_AD[TDSAdIN].Addr++] = de_AdTemp;				// 读取AD值 10Bit
					}
				}
			else {
						d_AD[TDSAdIN].Mid = Sort(d_AD[TDSAdIN].Temp,c_AD_SAMPLE_MAX);
						d_AD[TDSAdIN].Addr = 0;					
				}
//			}
//			else{
//				d_AD[TDSAdIN].Addr = 0;
//			}
		}
#endif		
		s_ADCSCAN_Step++;
		if (s_ADCSCAN_Step >= AD_Array_Max){
			s_ADCSCAN_Step = 0;
		}
}

// 冒泡法排序，返回中间值
uint16_t Sort(uint16_t Sort[],uint8_t de_size)
{
	uint8_t x,y;
	uint16_t Sort_Temp;
	
	if(de_size > 0)
		de_size -= 1;
	else
		return 0;

	for(y=0;y<de_size;y++)
		for(x=0;x<de_size-y;x++)
			if(Sort[x] < Sort[x+1])
			{
				Sort_Temp = Sort[x];
				Sort[x]   = Sort[x+1];
				Sort[x+1] = Sort_Temp;
			}

	return Sort[de_size/2];
}











