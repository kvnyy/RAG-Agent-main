/**************************************************************************
 * Copyright	: Chipsun CO.,Ltd 2024
 * File name	: drv_pwm.c
 * Author	 	: 黄小岩
 * Version	 	: V0.1
 * Created Date	: 2024/8/21
 * Function 	: PWM初始化
 * Description	: 预置频率:PWM0-16KHz(BLDC马达),PWM1-4KHz(蜂鸣器),
***************************************************************************/
/*-------------------------------------------------------------------------/
Version Record:
Update List:	V0.0 2020/12/28 (黄小岩)
1.初始模板版本创建.

Update List:	V0.1 2024/8/21 (黄小岩)
1.移植到当前项目.

**------------------------------------------------------------------------*/

/*include---------------------------------------------------*/
#include "drv_pwm.h"
#include "main.h"
/*----------------------------------------------------------*/

/*-------------------------------------------------------------------------/
> PWM应用说明(BYD):
> PWM0-调节占空比(4K)Hz,用于BLDC马达驱动.
**------------------------------------------------------------------------*/

/*define----------------------------------------------------*/


/*Global Variable-------------------------------------------*/
PWM0_HandleTypeDef PWM0_InitStruct;

uint16_t g_PWM0_CycleSet_init = 0;	// 周期.100%
uint16_t g_PWM0_DutySet_init = 0;	// 初始占空比

/*Function declare------------------------------------------*/
void PWM0_init(void);				// pwm0.init
void PWM0_config(void);				// pwm0.参数设置
void PWM0_on(PWM0_HandleTypeDef *hpwm0);	// pwm0.开启
void PWM0_off(PWM0_HandleTypeDef *hpwm0);	// pwm0.关闭
void pwm0d_DutyRatio_set(PWM0_HandleTypeDef *hpwm0,uint16_t sPwm0d_rank);	// pwm0e.比率设置占空比
//void pwm0e_DutyRank_set(PWM0_HandleTypeDef *hpwm0,uint16_t sPwm0e_rank);	// pwm0e.等级设置占空比

//void PWM0D_AdvTimerPortCfg(void);					// PWM0D.端口初始化
//void PWM0D_ChangeMode_sub(uint8_t u8_sPwm_Af);	// PWM0D.端口功能更改

/*Function--------------------------------------------------*/
/*----------Start of program code----------*/

//==============================================================================//
/*
 *@Function		: void PWM0_init(void)
 *@Description	: pwm0.init
 *Detailed		: pwm0E:[PA8];4KHz
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//==============================================================================//
void PWM0_init(void)
{
	uint32_t s_u32_buf;
	
	PWM0_config();			// pwm0.参数设置
	PWM0E_Set(&PWM0_InitStruct,4000,0);	// pwm0e.set 4KHz-0%
	g_PWM0_CycleSet_init = PWM0_InitStruct.Instance->MOD;	// 读取.脉冲周期
	s_u32_buf = (uint32_t) ((g_PWM0_CycleSet_init * 50) / 100);	// 30%
	g_PWM0_DutySet_init = (uint16_t) s_u32_buf;
	pwm0d_DutyRatio_set(&PWM0_InitStruct,g_PWM0_DutySet_init);
	PWM0_off(&PWM0_InitStruct);
}
//==============================================================================//
/*
 *@Function		: void PWM0_config(void)
 *@Description	: pwm0.参数设置
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//==============================================================================//
void PWM0_config(void)
{   
    PWM0_InitStruct.Instance = PWM0;
    PWM0_InitStruct.Init.ClkSel = PWM0_CLKSEL_24M;		/* PWM0模块时钟选择（PWM0_CLKSEL_24M表示时钟24MHz）*/
    PWM0_InitStruct.Init.IntEn = PWM0_CNTINTDISABLE;	/* PWM0计数溢出中断使能选择（PWM0_CNTINTDISABLE表示计数溢出中断不使能）*/
	  PWM0_InitStruct.Init.Ch0PolSel = PWM0_CH0CNTOVOUTH;	/* PWM0通道0极性选择（PWM0_CH0CNTOVOUTH表示计数溢出输出高）*/
    PWM0_InitStruct.Init.Ch1PolSel = PWM0_CH1CNTOVOUTH; 
    PWM0_InitStruct.Init.Ch2PolSel = PWM0_CH2CNTOVOUTH; 
    PWM0_InitStruct.Init.Ch3PolSel = PWM0_CH3CNTOVOUTL; //PWM0.D (L) 
    PWM0_InitStruct.Init.Ch4PolSel = PWM0_CH4CNTOVOUTH; // pwm0.e (H)
    PWM0_InitStruct.Init.Ch0_En = PWM0_CH0DISABLE;		/* PWM0通道0输出使能选择（PWM0_CNTINTDISABLE表示PWM0通道0输出使能）*/
    PWM0_InitStruct.Init.Ch1_En = PWM0_CH1DISABLE;
    PWM0_InitStruct.Init.Ch2_En = PWM0_CH2DISABLE; 
    PWM0_InitStruct.Init.Ch3_En = PWM0_CH3ENABLE;	   // pwm0.D (v)
    PWM0_InitStruct.Init.Ch4_En = PWM0_CH4DISABLE;   // pwm0.e (v)
	  
    PWM0_InitStruct.Init.Ch1CMod = PWM0_CH1DUTYCYCSEL_SELF; /* PWM0通道0通道占空比模式选择（PWM0_CH1DUTYCYCSEL_SELF表示PWM0通道1选择自身通道占空比）*/
    PWM0_InitStruct.Init.Ch2CMod = PWM0_CH2DUTYCYCSEL_SELF;
    PWM0_InitStruct.Init.Ch3CMod = PWM0_CH3DUTYCYCSEL_SELF;
    PWM0_InitStruct.Init.Ch4CMod = PWM0_CH4DUTYCYCSEL_SELF;
   
    if (HAL_PWM0_Init(&PWM0_InitStruct) != HAL_OK)
	{
		Error_Handler();
	}
}
//==============================================================================//
/*
 *@Function		: void HAL_PWM0_MspInit(PWM0_HandleTypeDef *hpwm0)
 *@Description	: pwm0.msp参数初始化
 *Detailed		: pwm0.其他参数初始化
 *@param in		: none
 *@param		: bf7807amxx_hal_pwm.c中有弱定义
 *@return		: none
 */
//==============================================================================//
/* HAL_PWM0_MspInit()函数用来设置PWM0模块其他相关参数，在HAL_PWM0_Init()函数中被调用 */
void HAL_PWM0_MspInit(PWM0_HandleTypeDef *hpwm0)
{
    if (hpwm0 ->Instance == PWM0)
    {
        __HAL_RCC_PWM0_CLK_ENABLE();
       
        GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.PWM_OUT_TypeDef.PWM_EN = PWM_0;
        GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.PWM_OUT_TypeDef.PWM_SEL = PWM0D;		// 端口映射
        HAL_GPIO_AF_Init(&GPIO_InitStruct);
    }
}
//==============================================================================//
/*
 *@Function		: void pwm0d_DutyRatio_set(PWM0_HandleTypeDef *hpwm0,uint16_t sPwm0d_rank)
 *@Description	: pwm0d.比率设置占空比
 *@param in		: sPwm0d_ratio
 *@param		: [sPwm0d_ratio]:比率 (0~100)
 *@return		: none
 */
//==============================================================================//
void pwm0d_DutyRatio_set(PWM0_HandleTypeDef *hpwm0,uint16_t sPwm0d_rank)
{
	uint32_t pwm0d_cnt = 0;
	
	pwm0d_cnt = hpwm0->Instance->MOD;
	
	if (sPwm0d_rank > pwm0d_cnt)
	{// 限值
		sPwm0d_rank = pwm0d_cnt;
	}
	
	hpwm0->Instance->DUTY_CH3 = sPwm0d_rank;
}
//==============================================================================//
/*
 *@Function		: void pwm0d_DutyRank_set(PWM0_HandleTypeDef *hpwm0,uint16_t sPwm0e_rank)
 *@Description	: pwm0e.等级设置占空比
 *@param in		: sPwm0e_rank
 *@param		: [sPwm0d_rank]:占空比值 (0~cycle)
 *@return		: none
 */
//==============================================================================//
//void pwm0e_DutyRank_set(PWM0_HandleTypeDef *hpwm0,uint16_t sPwm0e_rank)
//{
//	uint32_t pwm0e_cnt = 0;
//	
//	pwm0e_cnt = hpwm0->Instance->MOD;
//	
//	if (sPwm0e_rank > pwm0e_cnt)
//	{// 限值
//		sPwm0e_rank = pwm0e_cnt;
//	}
//	
//	hpwm0->Instance->DUTY_CH4 = sPwm0e_rank;
//}
//==============================================================================//
/*
 *@Function		: void PWM0_on(PWM0_HandleTypeDef *hpwm0)
 *@Description	: pwm0.开启
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//==============================================================================//
void PWM0_on(PWM0_HandleTypeDef *hpwm0)
{
	__HAL_PWM_ENABLE(hpwm0);		// 开启.pwm0
}
//==============================================================================//
/*
 *@Function		: void PWM0_off(PWM0_HandleTypeDef *hpwm0);
 *@Description	: pwm0.关闭
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//==============================================================================//
void PWM0_off(PWM0_HandleTypeDef *hpwm0)
{
	__HAL_PWM_DISABLE(hpwm0);		// 关闭.pwm0
}

/*----------End of program code----------*/
