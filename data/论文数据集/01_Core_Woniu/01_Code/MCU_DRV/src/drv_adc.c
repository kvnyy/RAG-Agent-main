/**************************************************************************
 * Copyright	: Chipsun CO.,Ltd 2024
 * File name	: drv_adc.C
 * Author	 	: 
 * Version	 	: V0.1
 * Created Date	: 2024/8/21
 * Function 	: ADC初始化
 * Description	: 
***************************************************************************/
/*-------------------------------------------------------------------------/
Version Record:
Update List:	V0.1 2024/10/8 
1.移植到当前项目.

**------------------------------------------------------------------------*/

/*include---------------------------------------------------*/
#include "drv_adc.h"
#include "main.h"

/*define----------------------------------------------------*/

/*Global Variable-------------------------------------------*/
ADC_HandleTypeDef ADC_InitStruct;

/*Function declare------------------------------------------*/
void ADC_init(void);

/*Function--------------------------------------------------*/
/*----------Start of program code----------*/
//==============================================================================//
/*
 *@Function		: void ADC_init(void)
 *@Description	: adc.init
 *Detailed		: 
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//==============================================================================//
void ADC_init(void)
{
	ADC_InitStruct.Instance = ADC;
	ADC_InitStruct.Init.Spt = 5;      /* ADC采样时间配置寄存器 */
	ADC_InitStruct.Init.Adcwnum = ADC_WNUMSEL_31ADCCLK;    /* ADC采样完毕后距离转换间隔时间（ADC_WNUMSEL_31ADCCLK表示间隔31*ADC_CLK）*/
	ADC_InitStruct.Init.Sambg = ADC_SAMBGSEL_1ADCCLK;      /* 采样时序与比较时序间隔选择（ADC_SAMBGSEL_1ADCCLK表示间隔1*ADC_CLK）*/
	ADC_InitStruct.Init.Samdel = ADC_SAMPLEDELAYTIME_2CLK; /* 采样延迟时间选择（ADC_SAMPLEDELAYTIME_2CLK表示延迟2*ADC_CLK）*/
	ADC_InitStruct.Init.AdcClk = ADC_FREQUENCEDEISEL_8M;   /* ADC_CLK 分频选择，当选择 ADC_VREF 输出时，频率必须≤3MHZ */
	ADC_InitStruct.Init.VrefSel = ADC_OUTSIGSRC_VCC;       /* 选择输出信号来源（ADC_OUTSIGSRC_VCC表示选择VCC作为输出信号）*/
	ADC_InitStruct.Init.VrefVolSel = ADC_OUTMODESIG_2V;    /* ADC_VREF 输出模式选择信号，ADC_CLK 频率必须≤3MHZ（ADC_OUTMODESIG_2V表示2V作为ADC参考电压）*/
	ADC_InitStruct.Init.VrefInAdcSel = ADC_INERVOLSEL_4PT1; /* 输入给ADC60的电压ADC60_VREF（ADC_INERVOLSEL_4PT1表示4.082V）*/
	ADC_InitStruct.Init.CtrlSel = ADC_FIRSTELIM_THENSAMPLE_2; /* ADC比较器失调消除选择信号*/
	ADC_InitStruct.Init.ISel0 = ADC_CPLOFFSETISEL_5u;       /* 选择BUFFER偏置电流（ADC_CPLOFFSETISEL_5u表示5uA）*/
	ADC_InitStruct.Init.ISel1 = ADC_OFFSETISEL_5u;          /* 选择比较器偏置电流（ADC_OFFSETISEL_5u表示5uA）*/
	ADC_InitStruct.Init.FilterRSel = ADC_WITHFILTER;        /* 输入信号滤波选择（ADC_WITHFILTER表示选择加RC滤波）*/
       
	ADC_InitStruct.Init.Addr = ADC_CHANNELSET_42;          /* ADC通道地址选择（ADC_CHANNELSET_42表示扫描通道ADC42）*/
	if (HAL_ADC_Init(&ADC_InitStruct) != HAL_OK)
	{
			Error_Handler();
	}	
}

/* HAL_ADC_MspInit()函数用来设置ADC模块其他相关参数，在HAL_ADC_Init()函数中被调用 */
void HAL_ADC_MspInit(ADC_HandleTypeDef* hadc)
{
	if(hadc->Instance == ADC)
	{
		__HAL_RCC_ADC_CLK_ENABLE();  
		__HAL_ADC_ENABLE();  /* 开启ADC模块 */
		
    /*漏水AD通道*/		
		GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = WATERLEAK_AD_PIN; /* 将开启的ADC对应IO口设置为输入 */
		GPIO_InitStruct.GPIO_InitTypeDefStructure.Tris = Input;
		HAL_GPIO_Init(&GPIO_InitStruct,WATERLEAK_AD_PORT);
		/**/
		GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = TDSTEMPOUT_AD_PIN; /* 将开启的ADC对应IO口设置为输入 */
		GPIO_InitStruct.GPIO_InitTypeDefStructure.Tris = Input;
		HAL_GPIO_Init(&GPIO_InitStruct,TDSTEMPOUT_AD_PORT);	
		/**/
		GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = TDSOUT_AD_PIN; /* 将开启的ADC对应IO口设置为输入 */
		GPIO_InitStruct.GPIO_InitTypeDefStructure.Tris = Input;
		HAL_GPIO_Init(&GPIO_InitStruct,TDSOUT_AD_PORT);

#ifdef TDS_IN_EN
		/**/
		GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = TDSTEMPIN_AD_PIN; /* 将开启的ADC对应IO口设置为输入 */
		GPIO_InitStruct.GPIO_InitTypeDefStructure.Tris = Input;
		HAL_GPIO_Init(&GPIO_InitStruct,TDSTEMPIN_AD_PORT);	
		/**/
		GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = TDSIN_AD_PIN; /* 将开启的ADC对应IO口设置为输入 */
		GPIO_InitStruct.GPIO_InitTypeDefStructure.Tris = Input;
		HAL_GPIO_Init(&GPIO_InitStruct,TDSIN_AD_PORT);		
#endif		
	}   
}




