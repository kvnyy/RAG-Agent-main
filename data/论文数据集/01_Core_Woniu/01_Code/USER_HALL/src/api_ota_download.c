/*incldue-------------------------------------------------------------*/
#include "api_ota_ymodem.h"
#include "api_iap_common.h"
/*define--------------------------------------------------------------*/

/*globle variable-----------------------------------------------------*/
pFunction boot_iap_fun;
uint32_t s_boot_iap_addr = 0;
/*function declare----------------------------------------------------*/

/*function------------------------------------------------------------*/
/**
  * @brief  Download a file via serial port
  * @param  None
  * @retval None
  */
void SerialDownload(void)
{
	
//  uint8_t Number[10] = "          ";
	int32_t Size = 0;
//	uint16_t d_sizelen_off;
//	CS_FourByte_Type d_datadeal_buf;
	uint32_t d_temp_val;
	uint32_t d_len_addr;
 #if OTA_TEST
	SerialPutString("Waiting for the file to be sent ... (press 'a' to abort)\n\r");
#endif
	Size = Ymodem_Receive(&tab_1024[0]);	// 死读
//  d_sizelen_off = Size % 1024;      //存储bin文件长度和校验码的位置，在文件最后增加
	d_len_addr = ApplicationAddress + Size - 8;
	d_temp_val = REG32(d_len_addr);
	s_binfile_len = d_temp_val;
	d_len_addr += 4;
	d_temp_val = REG32(d_len_addr);
	s_binfile_checksum = d_temp_val;
//	d_datadeal_buf.uniByte[0] = tab_1024[d_sizelen_off - 8];
//	d_datadeal_buf.uniByte[1] = tab_1024[d_sizelen_off - 7];
//	d_datadeal_buf.uniByte[2] = tab_1024[d_sizelen_off - 6];
//	d_datadeal_buf.uniByte[3] = tab_1024[d_sizelen_off - 5];	 	
//	s_binfile_len = d_datadeal_buf.uniDWord;
//  	
//	d_datadeal_buf.uniByte[0] = tab_1024[d_sizelen_off - 4];
//	d_datadeal_buf.uniByte[1] = tab_1024[d_sizelen_off - 3];
//	d_datadeal_buf.uniByte[2] = tab_1024[d_sizelen_off - 2];
//	d_datadeal_buf.uniByte[3] = tab_1024[d_sizelen_off - 1];
//  s_binfile_checksum = d_datadeal_buf.uniDWord;
//  DelayMs(100);	
  
	if (Size > 0)
	{
		#if OTA_TEST
		SerialPutString("\n\n\r Programming Completed Successfully!\n\r\r\n[ Name: ");
		SerialPutString(file_name);
		Int2Str(Number, Size);
		SerialPutString(",Size: ");
		SerialPutString(Number);
		SerialPutString(" Bytes]\r\n");
		#endif
		if (all_bindata_chk())
		{	//数据正确
			if (otaup_flag_save_fun())
			{
				/*切换运行*/
				/*关闭所有的中断*/
				HAL_NVIC_DisableIRQ(WDT_IRQ);
				HAL_NVIC_DisableIRQ(UART2_IRQ);
				HAL_NVIC_DisableIRQ(UART4_IRQ);
				HAL_NVIC_DisableIRQ(SysTick_IRQn);				
				/**/
				s_boot_iap_addr = *(__IO uint32_t*)(BOOT_LOAD_ADDR + 4);
				boot_iap_fun = (pFunction)s_boot_iap_addr;
				/* initialize user application's stack pointer */
				__set_MSP(*(__IO uint32_t*) BOOT_LOAD_ADDR);
					
				/* jump to iap function */
				boot_iap_fun();		
		//		g_OTA_Update |= C_OTA_UPDATE_OK;
		//		NVIC_SystemReset();				
			}							
		}
		WF_2G_otacmd = 0;
		g_otaup_msg.ymode_otaup_msg = 0;		
	}
	else if (Size == -1)
	{
		#if OTA_TEST
		SerialPutString("\n\n\rThe image size is higher than the allowed space memory!\n\r");
		#endif
//		g_OTA_Update |= C_OTA_UPDATE_NG;
//		NVIC_SystemReset();
	}
	else if (Size == -2)
	{
		#if OTA_TEST
		SerialPutString("\n\n\rVerification failed!\n\r");  //验证失败
		#endif
		//g_OTA_Update |= C_OTA_UPDATE_NG;

//		NVIC_SystemReset();
	}
	else if (Size == -3)
	{
		#if OTA_TEST
		SerialPutString("\r\n\nAborted by user.\n\r");  //由用户终止
		#endif
		
//		g_OTA_Update |= C_OTA_UPDATE_NG;
//	  NVIC_SystemReset();
	}
	else
	{
		#if OTA_TEST
		SerialPutString("\n\rFailed to receive the file!\n\r");  //接收文件失败
		
		#endif
//		g_OTA_Update |= C_OTA_UPDATE_NG;

//		NVIC_SystemReset();
	}
}


/*************************************END OF FILE***************************************/
