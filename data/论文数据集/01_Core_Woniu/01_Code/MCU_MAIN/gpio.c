/* Includes ------------------------------------------------------------------*/
#include "main.h"
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/*----------------------------------------------------------------------------*/
/* Configure GPIO                                                             */
/*----------------------------------------------------------------------------*/
/* USER CODE BEGIN 1 */

/* USER CODE END 1 */

GPIO_HandleTypeDef GPIO_InitStruct;

void User_GPIO_Init(void)
{
	/* GPIO clock enable */
	__HAL_RCC_GPIO_CLK_ENABLE();
	GPIO_InitStruct.Instance = GPIO;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.GPIO_Pin = GPIO_PIN_ALL;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.Odrain_en = DISABLE;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.PU_Px = DISABLE;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.State = Low_State;
	GPIO_InitStruct.GPIO_InitTypeDefStructure.Tris = Output;
	GPIO_InitStruct.GPIO_AFIO_TypeDefStructure.SW_IO_EN=1;
	
	HAL_GPIO_Init(&GPIO_InitStruct,GPIO_A);
	HAL_GPIO_Init(&GPIO_InitStruct,GPIO_B);
	HAL_GPIO_Init(&GPIO_InitStruct,GPIO_C);
	HAL_GPIO_Init(&GPIO_InitStruct,GPIO_D);
	
	HAL_GPIO_AF_Init(&GPIO_InitStruct);
}

/* USER CODE BEGIN 2 */

/* USER CODE END 2 */
