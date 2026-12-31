/**************************************************************************
 * Copyright	: Chipsun CO.,Ltd 2024
 * File name	: drv_gpio.c
 * Author	 	: 
 * Version	 	: V0.1
 * Created Date	: 2024/10/8
 * Function 	: GPIO初始化
 * Description	: 负载输出:LED灯、泵、阀、开关.
***************************************************************************/
/*include---------------------------------------------------*/
#include "drv_gpio.h"
/*define----------------------------------------------------*/
/*Global Variable-------------------------------------------*/
GPIO_HandleTypeDef GPIO_InitStruct;

/*Private Variable------------------------------------------*/

/*Function declare------------------------------------------*/
void Led_io_init(void);
void Valve_io_init(void);
void TapLed_io_init(void);
void test_io_init(void);
void HiLowSw_io_init(void);
void DipSw_io_init(void);
void Tds_io_init(void);
/*Function--------------------------------------------------*/
//==============================================================================//
/*
 *@Function		: void test_io_init(void)
 *@Description	: .IO端口初始化
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//==============================================================================//
void test_io_init(void)
{
	// GPIO时钟使能 //
	__HAL_RCC_GPIO_CLK_ENABLE();
	GPIO_InitStruct.Instance = GPIO;
  GPIO_InitStruct.GPIO_InitTypeDefStructure.Odrain_en = DISABLE;	
	GPIO_InitStruct.GPIO_InitTypeDefStructure.PU_Px = DISABLE;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.State = Low_State;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.Tris = Output;			// out
	GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.SW_IO_EN = SWD_ENABLE;	// SWD功能.有效

  //TEST IO
	GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_TEST_IO_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_TEST_IO_PORT);

  HAL_GPIO_AF_Init(&GPIO_InitStruct);	
}
//==============================================================================//
/*
 *@Function		: void Led_io_init(void)
 *@Description	: .IO端口初始化
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//==============================================================================//
void Led_io_init(void)
{
	// GPIO时钟使能 //
	__HAL_RCC_GPIO_CLK_ENABLE();
	GPIO_InitStruct.Instance = GPIO;
  GPIO_InitStruct.GPIO_InitTypeDefStructure.Odrain_en = DISABLE;	
	GPIO_InitStruct.GPIO_InitTypeDefStructure.PU_Px = DISABLE;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.State = Low_State;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.Tris = Output;			// out
	GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.SW_IO_EN = SWD_ENABLE;	// SWD功能.有效
	
	// led wat b
	GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_LED_WAT_B_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_LED_WAT_B_PORT);
	
	// led wat r
	GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_LED_WAT_R_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_LED_WAT_R_PORT);

  // led cf b
	GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_LED_CF_B_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_LED_CF_B_PORT);
	
  // led cf r
	GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_LED_CF_R_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_LED_CF_R_PORT);

  // led ro b
	GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_LED_RO_B_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_LED_RO_B_PORT);
	
  // led ro r
	GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_LED_RO_R_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_LED_RO_R_PORT);
	
  // led err b
	GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_LED_ERR_B_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_LED_ERR_B_PORT);
	
  // led err r
	GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_LED_ERR_R_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_LED_ERR_R_PORT);	
	
	HAL_GPIO_AF_Init(&GPIO_InitStruct);    
}

//==============================================================================//
/*
 *@Function		: void Valve_io_init(void)
 *@Description	: .IO端口初始化
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//==============================================================================//
void Valve_io_init(void)
{
	// GPIO时钟使能 //
	__HAL_RCC_GPIO_CLK_ENABLE();
	GPIO_InitStruct.Instance = GPIO;
  GPIO_InitStruct.GPIO_InitTypeDefStructure.Odrain_en = DISABLE;	
	GPIO_InitStruct.GPIO_InitTypeDefStructure.PU_Px = DISABLE;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.State = Low_State;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.Tris = Output;			// out
	GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.SW_IO_EN = SWD_ENABLE;	// SWD功能.有效

  /*PUMP */	
	GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_RO_PUMP_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_RO_PUMP_PORT);

  /*FLUSH VALVE*/
	GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_FLUSH_VALVE_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_FLUSH_VALVE_PORT); 
  
	/*QI PUMP*/
	GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_BREAK_VALVE_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_BREAK_VALVE_PORT); 	
	
  HAL_GPIO_AF_Init(&GPIO_InitStruct); 	
}

//==============================================================================//
/*
 *@Function		: void TapLed_io_init(void)
 *@Description	: .IO端口初始化
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//==============================================================================//
void TapLed_io_init(void)
{
	// GPIO时钟使能 //
	__HAL_RCC_GPIO_CLK_ENABLE();
	GPIO_InitStruct.Instance = GPIO;
  GPIO_InitStruct.GPIO_InitTypeDefStructure.Odrain_en = DISABLE;	
	GPIO_InitStruct.GPIO_InitTypeDefStructure.PU_Px = DISABLE;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.State = Low_State;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.Tris = Output;			// out
	GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.SW_IO_EN = SWD_ENABLE;	// SWD功能.有效

  //TAP LED ORG
	GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_TAP_LED_ORG_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_TAP_LED_ORG_PORT); 

  //TAP LED BLUE
	GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_TAP_LED_BLUE_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_TAP_LED_BLUE_PORT);

	//TAP HALL IN
	GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_TAP_LED_HALL_PIN;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.PU_Px = ENABLE;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.State = High_State;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.Tris = Input;			// in
	HAL_GPIO_Init(&GPIO_InitStruct,P_TAP_LED_HALL_PORT);	
	
  HAL_GPIO_AF_Init(&GPIO_InitStruct);	
}

//==============================================================================//
/*
 *@Function		: void TapLed_io_init(void)
 *@Description	: .IO端口初始化
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//==============================================================================//
void Waterleak_vcc_init(void)
{
	// GPIO时钟使能 //
	__HAL_RCC_GPIO_CLK_ENABLE();
	GPIO_InitStruct.Instance = GPIO;
  GPIO_InitStruct.GPIO_InitTypeDefStructure.Odrain_en = DISABLE;	
	GPIO_InitStruct.GPIO_InitTypeDefStructure.PU_Px = DISABLE;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.State = Low_State;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.Tris = Output;			// out
	GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.SW_IO_EN = SWD_ENABLE;	// SWD功能.有效

  //water ad vcc
  GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_WATER_VCC_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_WATER_VCC_PORT);	
}

//==============================================================================//
/*
 *@Function		: void Tds_io_init(void)
 *@Description	: .IO端口初始化
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//==============================================================================//
void Tds_io_init(void)
{
	// GPIO时钟使能 //
	__HAL_RCC_GPIO_CLK_ENABLE();
	GPIO_InitStruct.Instance = GPIO;
  GPIO_InitStruct.GPIO_InitTypeDefStructure.Odrain_en = DISABLE;	
	GPIO_InitStruct.GPIO_InitTypeDefStructure.PU_Px = DISABLE;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.State = Low_State;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.Tris = Output;			// out
	GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.SW_IO_EN = SWD_ENABLE;	// SWD功能.有效

  //TDSOUT ad vcc
  GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_TDSOUT_VCC_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_TDSOUT_VCC_PORT);
 
  //TDSOUT ad gnd
  GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_TDSOUT_GND_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_TDSOUT_GND_PORT);

  //TDSIN ad vcc
  GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_TDSIN_VCC_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_TDSIN_VCC_PORT);
 
  //TDSIN ad gnd
  GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_TDSIN_GND_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_TDSIN_GND_PORT);
}

//==============================================================================//
/*
 *@Function		: void HiLowSw_io_init(void)
 *@Description	: .IO端口初始化
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//==============================================================================//
void HiLowSw_io_init(void)
{
	// GPIO时钟使能 //
	__HAL_RCC_GPIO_CLK_ENABLE();
	GPIO_InitStruct.Instance = GPIO;
//	GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = GPIO_PIN_ALL;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.Odrain_en = DISABLE;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.PU_Px = ENABLE;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.State = High_State;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.Tris = Input;				// in
	GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.SW_IO_EN = SWD_ENABLE;	// SWD功能.有效

  //HI SW IN
	GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_HIGHTSW_CHK_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_HIGHTSW_CHK_PORT); 

  //LOW SW IN
	GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_LOWSW_CHK_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_LOWSW_CHK_PORT);

  HAL_GPIO_AF_Init(&GPIO_InitStruct);	
}

//==============================================================================//
/*
 *@Function		: void DipSw_io_init(void)
 *@Description	: .IO端口初始化
 *@param in		: none
 *@param		: none
 *@return		: none
 */
//==============================================================================//
void DipSw_io_init(void)
{
	// GPIO时钟使能 //
	__HAL_RCC_GPIO_CLK_ENABLE();
	GPIO_InitStruct.Instance = GPIO;
//	GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = GPIO_PIN_ALL;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.Odrain_en = DISABLE;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.PU_Px = ENABLE;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.State = High_State;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.Tris = Input;				// in
	GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.SW_IO_EN = SWD_ENABLE;	// SWD功能.有效

  //DIP1 IN
 	GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_DIP1_SW_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_DIP1_SW_PORT);

  //DIP2 IN
 	GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = P_DIP2_SW_PIN;
	HAL_GPIO_Init(&GPIO_InitStruct,P_DIP2_SW_PORT);

	HAL_GPIO_AF_Init(&GPIO_InitStruct);   	
}

