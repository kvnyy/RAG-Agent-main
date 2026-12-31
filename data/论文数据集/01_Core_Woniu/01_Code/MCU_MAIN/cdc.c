/* Includes ------------------------------------------------------------------*/
#include "cdc.h"

#ifdef HAL_CDC_MODULE_ENABLED
	#if SNS_NUM
CDC_HandleTypeDef cdc_init;
void User_CDC_Init(void)
{
    cdc_init.Instance = CDC;
    cdc_init.Init.RESO = CDC_COUNTERBIT_14;//CDC电容扫描分辨率选择CDC_COUNTERBIT_14(14bit)。
    cdc_init.Init.VTHSel = CDC_VTHSEL_3PT5V;//CDC参考电压选择CDC_VTHSEL_3PT5V(3.5V),注：VCC-VTH>0.5V
    cdc_init.Init.RBSet = CDC_RBSEL_60K;//CDC RB电阻选择CDC_RBSEL_60K(60K) 
    cdc_init.Init.PrsDiv = 62;//CDC前端充放电时钟频率选择,0~61:固定频率：F=F48M/2/(PRS_DIV+4)，即（6M~369k）,62:1MHz~1.5MHz~3MHz正态分布，63:1MHz~1.5MHz~3MHz均匀分布
    cdc_init.Init.PreDisChargeSel = CDC_PREDISCHRG_10US;//CDC预充电时间选择10us
    cdc_init.Init.PreChargeSel = CDC_PRECHRG_40US;//CDC预放电时间选择40us
    cdc_init.Init.DetectSpeed = CDC_COUNTCLKFRE_12M;//CDC采样计数时钟频率选择12MHz

    HAL_CDC_Init(&cdc_init);
}

/* HAL_CDC_MspInit()函数用来设置CDC模块其他相关参数，在HAL_CDC_Init()函数中被调用 */
void HAL_CDC_MspInit(CDC_HandleTypeDef *hcdc)
{
	
    __HAL_RCC_CDC_CLK_ENABLE();
    __HAL_CDC_ENABLE();

    HAL_NVIC_SetPriority(CDC_IRQ,0,0);
    HAL_NVIC_EnableIRQ(CDC_IRQ);
}


	#endif
#endif

