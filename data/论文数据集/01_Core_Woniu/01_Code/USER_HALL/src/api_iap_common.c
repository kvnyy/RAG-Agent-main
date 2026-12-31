
/*include--------------------------------------------------------------------------------*/
#include "api_iap_common.h"

/*globle variable-----------------------------------------------------------------------*/
//pFunction Jump_To_Application;
//uint32_t JumpAddress;
//uint32_t BlockNbr = 0, UserMemoryMask = 0;
//__IO uint32_t FlashProtection = 0;
IAPUP_INFO_T g_otaflag_info = {0x00000000,0x00000000,0x00000000};
extern uint32_t FlashDestination;
uint8_t g_ymoderx_keydata = 0;
_Bool g_ymodrx_f = 0;
uint32_t s_binfile_len = 0;
uint32_t s_binfile_checksum = 0;
/*private variable---------------------------------------------------------------------*/
/*local variable-----------------------------------------------------------------------*/

/*function-----------------------------------------------------------------------------*/
/**
  * @brief  Convert an Integer to a string   整数转换字符串
  * @param  str: The string
  * @param  intnum: The intger to be converted
  * @retval None
  */
void Int2Str(uint8_t* str, int32_t intnum)
{
  uint32_t i, Div = 1000000000, j = 0, Status = 0;

  for (i = 0; i < 10; i++)
  {
    str[j++] = (intnum / Div) + 48;

    intnum = intnum % Div;
    Div /= 10;
    if ((str[j-1] == '0') & (Status == 0))
    {
      j = 0;
    }
    else
    {
      Status++;
    }
  }
}

/**
  * @brief  Convert a string to an integer  字符串转换为整型
  * @param  inputstr: The string to be converted
  * @param  intnum: The intger value
  * @retval 1: Correct
  *         0: Error
  */
uint32_t Str2Int(uint8_t *inputstr, int32_t *intnum)
{
  uint32_t i = 0, res = 0;
  uint32_t val = 0;

  if (inputstr[0] == '0' && (inputstr[1] == 'x' || inputstr[1] == 'X'))
  {
    if (inputstr[2] == '\0')
    {
      return 0;
    }
    for (i = 2; i < 11; i++)
    {
      if (inputstr[i] == '\0')
      {
        *intnum = val;
        /* return 1; */
        res = 1;
        break;
      }
      if (ISVALIDHEX(inputstr[i]))
      {
        val = (val << 4) + CONVERTHEX(inputstr[i]);
      }
      else
      {
        /* return 0, Invalid input */
        res = 0;
        break;
      }
    }
    /* over 8 digit hex --invalid */
    if (i >= 11)
    {
      res = 0;
    }
  }
  else /* max 10-digit decimal input */
  {
    for (i = 0;i < 11;i++)
    {
      if (inputstr[i] == '\0')
      {
        *intnum = val;
        /* return 1 */
        res = 1;
        break;
      }
      else if ((inputstr[i] == 'k' || inputstr[i] == 'K') && (i > 0))
      {
        val = val << 10;
        *intnum = val;
        res = 1;
        break;
      }
      else if ((inputstr[i] == 'm' || inputstr[i] == 'M') && (i > 0))
      {
        val = val << 20;
        *intnum = val;
        res = 1;
        break;
      }
      else if (ISVALIDDEC(inputstr[i]))
      {
        val = val * 10 + CONVERTDEC(inputstr[i]);
      }
      else
      {
        /* return 0, Invalid input */
        res = 0;
        break;
      }
    }
    /* Over 10 digit decimal --invalid */
    if (i >= 11)
    {
      res = 0;
    }
  }

  return res;
}

/**
  * @brief  Get an integer from the HyperTerminal  从上位机取一个整数
  * @param  num: The inetger
  * @retval 1: Correct
  *         0: Error
  */
uint32_t GetIntegerInput(int32_t * num)
{
  uint8_t inputstr[16];

  while (1)
  {
    GetInputString(inputstr);
    if (inputstr[0] == '\0') continue;
    if ((inputstr[0] == 'a' || inputstr[0] == 'A') && inputstr[1] == '\0')
    {
      SerialPutString("User Cancelled \r\n");
      return 0;
    }

    if (Str2Int(inputstr, num) == 0)
    {
      SerialPutString("Error, Input again: \r\n");
    }
    else
    {
      return 1;
    }
  }
}

/**
  * @brief  Test to see if a key has been pressed on the HyperTerminal 
  * @param  key: The key pressed                                       
  * @retval 1: Correct
  *         0: Error
  */
uint32_t SerialKeyPressed(uint8_t *key)
{
	if(g_ymodrx_f)
  {
		g_ymodrx_f = 0;
		*key  =  g_ymoderx_keydata;
	 return 1;
  }
  else
  {
    return 0;
  }
}

/**
  * @brief  Get a key from the HyperTerminal  从上位机上获取按键值
  * @param  None
  * @retval The Key Pressed
  */
uint8_t GetKey(void)
{
  uint8_t key = 0;

  /* Waiting for user input */
  while (1)
  {
    if (SerialKeyPressed((uint8_t*)&key)) break;
  }
  return key;

}

/**
  * @brief  Print a character on the HyperTerminal
  * @param  c: The character to be printed
  * @retval None
  */
void SerialPutChar(uint8_t c)
{
	SET_BIT(UART3->STATE_CLR,UART_STATE_CLR_TXEMFCL);
	UART3->BUF = c;
	while(READ_BIT(UART3->STATE,UART_STATE_TXEMF) == 0);
	SET_BIT(UART3->STATE_CLR,UART_STATE_CLR_TXEMFCL);
}

/**
  * @brief  Print a string on the HyperTerminal 
  * @param  s: The string to be printed  打印字符串
  * @retval None
  */
void Serial_PutString(uint8_t *s)
{
  while (*s != '\0')
  {
    SerialPutChar(*s);
    s++;
  }
}

/**
  * @brief  Get Input string from the HyperTerminal  上位机上获取字符串
  * @param  buffP: The input string
  * @retval None
  */
void GetInputString (uint8_t * buffP)
{
  uint32_t bytes_read = 0;
  uint8_t c = 0;
  do
  {
    c = GetKey();
    if (c == '\r')
      break;
    if (c == '\b') /* Backspace */
    {
      if (bytes_read > 0)
      {
        SerialPutString("\b \b");
        bytes_read --;
      }
      continue;
    }
    if (bytes_read >= CMD_STRING_SIZE )
    {
      SerialPutString("Command string size overflow\r\n");
      bytes_read = 0;
      continue;
    }
    if (c >= 0x20 && c <= 0x7E)
    {
      buffP[bytes_read++] = c;
      SerialPutChar(c);
    }
  }
  while (1);
  SerialPutString(("\n\r"));
  buffP[bytes_read] = '\0';
}

/**
  * @brief  Calculate the number of pages  计算页大小
  * @param  Size: The image size
  * @retval The number of pages
  */
uint32_t FLASH_PagesMask(__IO uint32_t Size)
{
  uint32_t pagenumber = 0x0;
  uint32_t size = Size;

  if ((size % FLASH_PAGE_SIZE) != 0)
  {
    pagenumber = (size / FLASH_PAGE_SIZE) + 1;
  }
  else
  {
    pagenumber = size / FLASH_PAGE_SIZE;
  }
  return pagenumber;

}

/*!
    \brief     all_bindata_chk
    \param[in]  
    \param[in]  
    \param[out] none
    \retval     state of FMC, refer to fmc_state_enum
*/
uint8_t all_bindata_chk(void)
{
	uint8_t ret_val = 0;
	uint32_t readfalsh_addr;
	uint32_t checksum_cal = 0;
	uint32_t i;
	readfalsh_addr = ApplicationAddress;
	for(i=0;i<s_binfile_len;i++)
	{
		checksum_cal += *(uint8_t *)(readfalsh_addr);
		readfalsh_addr++;
	}
	if (checksum_cal == s_binfile_checksum)
	{
		ret_val = 1;
	}
	return ret_val;
}

/*!
    \brief     otaup_flag_save_fun
    \param[in]  
    \param[in]  
    \param[out] none
    \retval     state of FMC, refer to fmc_state_enum
*/
uint8_t otaup_flag_save_fun(void)
{
	uint32_t d_erase_page_temp;
	CS_FourByte_Type d_datadeal_buf;
	uint8_t ret_temp = 0;
	uint8_t flash_writer_cnt = 0;
	g_otaflag_info.flag_val = IAPUP_FLAG_VAL;
	g_otaflag_info.binfile_len = s_binfile_len;
	g_otaflag_info.binfile_chksum = s_binfile_checksum;
	d_erase_page_temp = IAP_OTAUP_FLAG_ADDR/512;
	while(!ret_temp)
	{
		HAL_FLASH_MainPageErase((uint8_t)d_erase_page_temp);		
		HAL_WDT_SetTime(&WDT_InitStruct,WDT_TIME_SEL_2304MS); //喂狗
		flash_writer_usr_word_fun(sizeof(g_otaflag_info),(uint8_t *)(&g_otaflag_info),IAP_OTAUP_FLAG_ADDR);
		/*读取数据验证*/
		d_datadeal_buf.uniByte[0] = *(uint8_t *)(IAP_OTAUP_FLAG_ADDR);
		d_datadeal_buf.uniByte[1] = *(uint8_t *)(IAP_OTAUP_FLAG_ADDR + 1);
		d_datadeal_buf.uniByte[2] = *(uint8_t *)(IAP_OTAUP_FLAG_ADDR + 2);
		d_datadeal_buf.uniByte[3] = *(uint8_t *)(IAP_OTAUP_FLAG_ADDR + 3);
		if (g_otaflag_info.flag_val == d_datadeal_buf.uniDWord)
		{
			ret_temp++;
		}
		/**/
		d_datadeal_buf.uniByte[0] = *(uint8_t *)(IAP_OTAUP_FLAG_ADDR + 4);
		d_datadeal_buf.uniByte[1] = *(uint8_t *)(IAP_OTAUP_FLAG_ADDR + 5);
		d_datadeal_buf.uniByte[2] = *(uint8_t *)(IAP_OTAUP_FLAG_ADDR + 6);
		d_datadeal_buf.uniByte[3] = *(uint8_t *)(IAP_OTAUP_FLAG_ADDR + 7);
		if (g_otaflag_info.binfile_len == d_datadeal_buf.uniDWord)
		{
			ret_temp++;
		}
		/**/
		d_datadeal_buf.uniByte[0] = *(uint8_t *)(IAP_OTAUP_FLAG_ADDR + 8);
		d_datadeal_buf.uniByte[1] = *(uint8_t *)(IAP_OTAUP_FLAG_ADDR + 9);
		d_datadeal_buf.uniByte[2] = *(uint8_t *)(IAP_OTAUP_FLAG_ADDR + 10);
		d_datadeal_buf.uniByte[3] = *(uint8_t *)(IAP_OTAUP_FLAG_ADDR + 11);
		if (g_otaflag_info.binfile_chksum == d_datadeal_buf.uniDWord)
		{
			ret_temp++;
		}
		if (ret_temp >= 3)
		{
			ret_temp = 3;
		}
		else
		{
			flash_writer_cnt++;
      if (flash_writer_cnt >= 3)
      {//允许写错3次
				ret_temp = 3;
			}
      else
      {
				ret_temp = 0;
			}				
		}			
		
	}
  return 	ret_temp;
}

/*!
    \brief      program a half word at the corresponding address
    \param[in]  address: address to program
    \param[in]  data: halfword to program
    \param[out] none
    \retval     state of FMC, refer to fmc_state_enum
*/
//HAL_StatusTypeDef flash_halfword_writer(uint32_t addr,uint16_t data)
//{
//	uint16_t data_buf_temp;
//	HAL_StatusTypeDef flash_state = HAL_OK;
//	flash_state=FLASH_WaitForLastOperation(FLASH_TIMEOUT_VALUE);
//	if (flash_state == HAL_OK){
//		SET_BIT(FLASH_CTRL->CTRL,FMC_CTRL_PG);
//		REG16(addr) = data;
//		flash_state = FLASH_WaitEnd(FLASH_TIMEOUT_VALUE);
//		CLEAR_BIT(FLASH_CTRL->CTRL,FMC_CTRL_PG);
//	}
//	data_buf_temp = REG16(addr);
//	if (data_buf_temp == data)
//	{
//		flash_state = HAL_OK;
//	}
//	else
//	{
//		flash_state = HAL_ERROR;
//	}
//	return flash_state;
//}

/*!
    \brief      program a word at the corresponding address
    \param[in]  address: address to program
    \param[in]  data: halfword to program
    \param[out] none
    \retval     state of FMC, refer to fmc_state_enum
*/
HAL_StatusTypeDef flash_word_writer(uint32_t addr,uint32_t data)
{
	uint32_t data_buf_temp;
	HAL_StatusTypeDef flash_state = HAL_OK;
	flash_state=FLASH_WaitForLastOperation(FLASH_TIMEOUT_VALUE);
	if (flash_state == HAL_OK){
		SET_BIT(FLASH_CTRL->CTRL,FMC_CTRL_PG);
		REG32(addr) = data;
		flash_state = FLASH_WaitEnd(FLASH_TIMEOUT_VALUE);
		CLEAR_BIT(FLASH_CTRL->CTRL,FMC_CTRL_PG);
	}
	data_buf_temp = REG32(addr);
	if (data_buf_temp == data)
	{
		flash_state = HAL_OK;
	}
	else
	{
		flash_state = HAL_ERROR;
	}
	return flash_state;	
}


/**
  * @brief  flash_writer_usr_fun
  * @param  None
  * @retval None
  */
//void flash_writer_usr_fun(uint16_t data_len,uint8_t *data,uint32_t start_addr)
//{
//	uint16_t i,temp;
//	HAL_StatusTypeDef state;	
//	state=HAL_FLASH_Unlock();	
//  for(i=0;i<data_len/2;i++)
//	{	  
//	  state = flash_halfword_writer(start_addr,*(uint16_t *)data);
//    if (state != HAL_OK)
//		{
//			return;
//		}
//    data += 2;
//    start_addr += 2;		
//	}
//	if (data_len % 2)
//	{
//		temp = *data | 0xff00;
//		state = flash_halfword_writer(start_addr,temp);
//	}
//	
////	if(HAL_FLASH_MainPageReadWord(Page,Address)== Data)
////	{
////			state = HAL_OK;
////	}
////	else
////	{
////			state = HAL_ERROR;
////	}
//	
//	HAL_FLASH_Lock();
//	
//	HAL_FLASH_PER_Lock();    
//}

/**
  * @brief  flash_writer_usr_word_fun
  * @param  None
  * @retval None
  */
void flash_writer_usr_word_fun(uint16_t data_len,uint8_t *data,uint32_t start_addr)
{
	uint16_t i;
	uint8_t d_temp_cal;
	uint32_t temp;
	HAL_StatusTypeDef state;	
	state=HAL_FLASH_Unlock();	
  for(i=0;i<data_len/4;i++)
	{	 
//    temp = *((uint16_t *)(data + 2));
//    temp <<= 16;
//    temp |= *((uint16_t *)data); 
    temp = *((uint32_t *)data); 	
	  state = flash_word_writer(start_addr,temp);
    if (state != HAL_OK)
		{
			return;
		}
    data += 4;
    start_addr += 4;		
	}
	d_temp_cal = data_len % 4;
	if (d_temp_cal > 0)
	{
    if (d_temp_cal == 1)
		{
			temp = *data | 0xffffff00;
		}
		else if (d_temp_cal == 2)
		{
			temp = 0xffff0000;
		}
		else
		{
			temp = *data | 0xff000000;
		}
		state = flash_word_writer(start_addr,temp);
	}
	
//	if(HAL_FLASH_MainPageReadWord(Page,Address)== Data)
//	{
//			state = HAL_OK;
//	}
//	else
//	{
//			state = HAL_ERROR;
//	}
	
	HAL_FLASH_Lock();
	
	HAL_FLASH_PER_Lock(); 	
}

/**
  * @brief  flash_erase_usr_fun
  * @param  None
  * @retval None
  */
void flash_erase_usr_fun(uint32_t start_addr,uint32_t end_addr)
{
	uint32_t d_erase_page_temp;
	while(start_addr < end_addr)
	{
		d_erase_page_temp = start_addr/FLASH_PAGE_SIZE;
		HAL_FLASH_MainPageErase((uint8_t)d_erase_page_temp);
		start_addr += FLASH_PAGE_SIZE;
	}
}

/**
  * @brief  Disable the write protection of desired pages  禁止需要的页写保护
  * @param  None
  * @retval None
  */
void FLASH_DisableWriteProtectionPages(void)
{
//  uint32_t  WRPR = 0;
//  fmc_state_enum fmc_state=FMC_READY;
	
//  WRPR = ob_write_protection_get();

  /* Test if user memory is write protected */
//  if ((WRPR & (~UserMemoryMask)) != (~UserMemoryMask))
//  {  	  
//	 fmc_state = ob_write_protection_enable(WRPR & (~UserMemoryMask));

//    if (fmc_state == FMC_READY)
//    {
//      SerialPutString("Write Protection disabled...\r\n");
//      SerialPutString("...and a System Reset will be generated to re-load the new option bytes\r\n");

//      /* Generate System Reset to load the new option byte values */
//      NVIC_SystemReset();
//    }
//    else
//    {
//      SerialPutString("Error: Flash write unprotection failed...\r\n");
//    }
//  }
//  else
//  {
//    SerialPutString("Flash memory not write protected\r\n");
//  }
}

/**
  * @brief  Display the Main Menu on to HyperTerminal 上位机显示
  * @param  None
  * @retval None
  */
//bit0-bit30,每个bit代表4k，bit31代表剩下的 
//void Main_Menu(void)
//{
//  uint8_t key = 0;
//	
//  BlockNbr=(FlashDestination - 0x08000000)/0x1000;
//  
//  if((FlashDestination - 0x08000000)/0x1000)
//  {
//	  BlockNbr+=1;
//  }
//  for(uint8_t i=0;i<BlockNbr;i++)
//  {
//	  UserMemoryMask+=(i<<1);
//  }
//  UserMemoryMask=~UserMemoryMask;
//  
//  /* Test if any page of Flash memory where program user will be loaded is write protected */
//  if ((ob_write_protection_get() & UserMemoryMask) != UserMemoryMask)
//  {
//    FlashProtection = 1;
//  }
//  else
//  {
//    FlashProtection = 0;
//  }

//  while (1)
//  {
//    SerialPutString("\r\n================== Main Menu ============================\r\n\n");
//    SerialPutString("  Download Image To the STM32F303 Internal Flash ------- 1\r\n\n");
//    SerialPutString("  Upload Image From the STM32F303 Internal Flash ------- 2\r\n\n");
//    SerialPutString("  Execute The New Program ------------------------------ 3\r\n\n");
//    
//    if(FlashProtection != 0)
//    {
//      SerialPutString("  Disable the write protection ------------------------- 4\r\n\n");
//    }
//    
//    SerialPutString("==========================================================\r\n\n");
//    
//    key = GetKey();

//    if (key == 0x31)
//    {
//      /* Download user application in the Flash */
//      SerialDownload();
//    }
//    else if (key == 0x32)
//    {
//      /* Upload user application from the Flash */
//      SerialUpload();
//    }
//    else if (key == 0x33)
//    {
//		if (((*(__IO uint32_t*)ApplicationAddress) & 0x2FFE0000 ) == 0x20000000) //判断栈顶地址是否在合法范围内
//		{
//		  JumpAddress = *(__IO uint32_t*) (ApplicationAddress + 4);

//		  /* Jump to user application */
//		  Jump_To_Application = (pFunction) JumpAddress;
//		  /* Initialize user application's Stack Pointer */
//		  __set_MSP(*(__IO uint32_t*) ApplicationAddress);
//		  Jump_To_Application();
//		}
//    }
//    else if ((key == 0x34) && (FlashProtection == 1))
//    {
//      /* Disable the write protection of desired pages */
//      FLASH_DisableWriteProtectionPages();
//    }
//    else
//    {
//      if (FlashProtection == 0)
//      {
//        SerialPutString("Invalid Number ! ==> The number should be either 1, 2 or 3\r");
//      }
//      else
//      {
//        SerialPutString("Invalid Number ! ==> The number should be either 1, 2, 3 or 4\r");
//      } 
//    }
//  }
//}



/****************************************END OF FILE****************************************/
