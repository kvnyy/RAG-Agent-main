#ifndef __BF7612CMXX_API_EEP_H__
#define __BF7612CMXX_API_EEP_H__


#define EEPROM_EN											0	// 1:使能编译，0:不使能编译
#define EEPROM_FRAME_RW 							0//EEP帧读写， 1:使能编译，0:不使能编译
#define EEPROM_DATA_LEN								1//1、5、13、29、61、125数据字节长度，帧长度为 EEPROM_DATA_LEN + 3(校验码1、校验码2、结束码)
#define EEPROM_FRAM_LEN (EEPROM_DATA_LEN+3)

#define EEPROM_ERASE_TIMER_SET(x)  		{SPROG_TIM &= (~0x1F);SPROG_TIM |= (0x1F&x);}//擦出时间选择(0~9)：EEP_SELECT = 0时，1ms~10ms(步进1ms)+0.13ms,EEP_SELECT = 1时，0~9:0.5ms~5ms(0.5)+0.065ms
#define EEPROM_WRITE_TIMER_SET(x)  		{SPROG_TIM &= (~0xE0);SPROG_TIM |= (0xE0&(x<<5));}//默认固定为2，字节写时间固定23.5us

//0x20地址的REG_DATA[0]:EEP_SELECT写1为选择NVR3和NVR4作为EEP功能,写0为选择mainblock最后1K作为EEP功能
#define EEP_SEL(reg_addr,reg_data) Write_REG(reg_addr,reg_data)


#if EEPROM_EN

	#if EEPROM_FRAME_RW
		extern bit Eep_Erase_Flag;
		extern bit Eep_Erase_EN;
		extern bit Eep_First_Check;
		extern bit Eeprom_Erase_Page_Chcek(void);
		extern bit Eeprom_Frame_Write(uchar page,uchar *p_eep_data);
		extern bit Eeprom_Frame_Read(uchar page,uchar *p_read_eep_data);
	#endif

	extern uchar xdata Eeprom_Fram_Write_Buffer[];
	extern uchar xdata Eeprom_Fram_Read_Buffer[];

	extern void Eeprom_Init(void);
	extern void Eeprom_Erase_Page(void);
	extern bit Eeprom_Write_Byte(uchar page,uint addr,uchar write_byte);
	extern bit Eeprom_Write_NBytes(uchar page,uint addr,uchar *write_data,uint length);
	extern uchar Eeprom_Read_Byte(uchar page,uint Byte_N);
	
	extern void NVR_Erase_Page(uchar nvr);
	extern bit NVR_Write_Byte(uchar nvr,uint addr,uchar write_byte);
	extern bit NVR_Write_NBytes(uchar nvr,uint addr,uchar *write_data,uint length);
	extern uchar NVR_Read_Byte(uchar nvr,uint Byte_N);
#endif
	
#endif