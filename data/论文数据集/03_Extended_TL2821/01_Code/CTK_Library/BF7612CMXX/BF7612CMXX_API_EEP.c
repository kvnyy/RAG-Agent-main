#include ".\CTK_Library\Config.h"
		
	#if (EEPROM_EN == 1)
		#pragma message "编译,EEPROM功能"
		
		#if EEPROM_FRAME_RW
			bit Eep_Erase_Flag = 0;
			bit Eep_Erase_EN = 1;
			bit Eep_First_Check = 0;
			uchar xdata Eeprom_Fram_Write_Buffer[EEPROM_DATA_LEN] = {0};
			uchar xdata Eeprom_Fram_Read_Buffer[EEPROM_FRAM_LEN] = {0};
			bit Eeprom_Erase_Page_Chcek(void);
			bit Eeprom_Frame_Write(uchar page,uchar *p_eep_data);
			bit Eeprom_Frame_Read(uchar page,uchar *p_read_eep_data);
		#endif
			
		uchar xdata Eeprom_Write_Buffer[10] = {0};
		void Eeprom_Init(void);
		void Eeprom_Erase_Page(void);
		bit Eeprom_Write_Byte(uchar page,uint addr,uchar write_byte);
		bit Eeprom_Write_NBytes(uchar page,uint addr,uchar *write_data,uint length);
		uchar Eeprom_Read_Byte(uchar page,uint Byte_N);
		
		//-----------------------------------------------------------------//
		//函数名称： void Eeprom_Init(void)
		//函数功能： Eeprom_Init擦写时间初始化
		//输入参数： 无
		//输出参数： 无
		//返 回 值： 无
		//-----------------------------------------------------------------//
		void Eeprom_Init(void)
		{
			EEPROM_ERASE_TIMER_SET(9);//擦出时间选择(0~9):0~22：EEP_SELECT = 0时，1ms~10ms(步进1ms)+0.13ms,EEP_SELECT = 1时，0~9:0.5ms~5ms(0.5)+0.065ms
			EEPROM_WRITE_TIMER_SET(2);//默认固定为2，字节写时间固定23.5us
		}
		
		#if EEPROM_FRAME_RW
		//-----------------------------------------------------------------//
		//函数名称： bit Eeprom_Erase_Page_Chcek(void)
		//函数功能： Eeprom页擦除,当Eep_Erase_EN == 1时，才允许擦除
		//输入参数： 无
		//输出参数： 无
		//返 回 值： 1:表示擦除成功; 0：表示擦除不成功
		//-----------------------------------------------------------------//
		bit Eeprom_Erase_Page_Chcek(void)
		{
				uint i = 0;
				if(Eep_First_Check == 0)
				{
					Eep_First_Check = 1;
					if(Eeprom_Frame_Read(0,Eeprom_Fram_Read_Buffer) == 0)//第一次上电校验数据
					{
							Eep_Erase_EN = 0;
							Eep_Erase_Flag = 1;
					}
				}
				if(Eep_Erase_EN == 1)
				{
										
					Eeprom_Erase_Page();
					
					Eep_Erase_Flag = 1;
					Eep_Erase_EN = 0;
					
					EA = 0;//关总中断；
					for (i= 0; i < 1024;i++)
					{
							if(Eeprom_Read_Byte(0,i)!= 0xFF)
							{
								Eep_Erase_Flag = 0;

								break;
							}
					}
					EA = 1;//开总中断
				
				}

				return Eep_Erase_Flag;
		}
		
		//-----------------------------------------------------------------//
		//函数名称： bit Eeprom_Frame_Write(uchar page,uchar *p_eep_data)
		//函数功能： Eeprom帧写数据
		//输入参数： uchar rank：选择将要写入的页；uchar *p_eep_data:帧写入的数据指针;
		//输出参数： 无
		//返 回 值： 0:写成功；1：写失败；
		//-----------------------------------------------------------------//
		
		bit Eeprom_Frame_Write(uchar page,uchar *p_eep_data)
		{	
				uint i = 0;
				uint j = 0;
				uchar check_sum = 0;
				uchar check1 = 0;
				uchar check2 = 0;
				uchar end = 0;
				
				for (i = 0; i < (1024/EEPROM_FRAM_LEN); i++)
				{
					check1 = Eeprom_Read_Byte(page,((i+1)*EEPROM_FRAM_LEN - 3));
					check2 = Eeprom_Read_Byte(page,((i+1)*EEPROM_FRAM_LEN - 2));
					end = Eeprom_Read_Byte(page,((i+1)*EEPROM_FRAM_LEN - 1));
					
					if((check1 != ~check2) && (end != 0XAE))//查找未写的帧地址，按照帧写入
					{
							check_sum = 0;
							for(j = (i*EEPROM_FRAM_LEN);j < ((i+1)*EEPROM_FRAM_LEN-3);j++)
							{
									check_sum += *(p_eep_data + (j-(i*EEPROM_FRAM_LEN)));
									Eeprom_Write_Byte(page,j,*(p_eep_data + (j-(i*EEPROM_FRAM_LEN))));
							}
							
							Eeprom_Write_Byte(page,((i+1)*EEPROM_FRAM_LEN-3),check_sum);
							Eeprom_Write_Byte(page,((i+1)*EEPROM_FRAM_LEN-2),~check_sum);
							Eeprom_Write_Byte(page,((i+1)*EEPROM_FRAM_LEN-1),0xAE);
							
							for(j = (i*EEPROM_FRAM_LEN);j < ((i+1)*EEPROM_FRAM_LEN-3);j++)//读校验
							{
									check_sum += Eeprom_Read_Byte(page,j);
							}
							check1 = Eeprom_Read_Byte(page,((i+1)*EEPROM_FRAM_LEN - 3));
							check2 = Eeprom_Read_Byte(page,((i+1)*EEPROM_FRAM_LEN - 2));
							end = Eeprom_Read_Byte(page,((i+1)*EEPROM_FRAM_LEN - 1));
							if((check1 == ~check2) && (end == 0XAE))
							{
									return 0;//读校验OK
							}
							else
							{
									return 1;//读校验Fail
							}
					}
					if(i == ((1024/EEPROM_FRAM_LEN-1)))
					{
						Eep_Erase_EN = 1;
						Eeprom_Erase_Page();
						check_sum = 0;
						for(j = (0*EEPROM_FRAM_LEN);j < ((0+1)*EEPROM_FRAM_LEN-3);j++)
						{
								check_sum += *(p_eep_data + (j-(0*EEPROM_FRAM_LEN)));
								Eeprom_Write_Byte(page,j,*(p_eep_data + (j-(0*EEPROM_FRAM_LEN))));
						}
						
						Eeprom_Write_Byte(page,((0+1)*EEPROM_FRAM_LEN-3),check_sum);
						Eeprom_Write_Byte(page,((0+1)*EEPROM_FRAM_LEN-2),~check_sum);
						Eeprom_Write_Byte(page,((0+1)*EEPROM_FRAM_LEN-1),0xAE);
					}
				}
				return 0;
		}
		
		//-----------------------------------------------------------------//
		//函数名称： bit Eeprom_Frame_Read(uchar page,uchar *p_read_eep_data)
		//函数功能： Eeprom帧读数据,查找最后写入的帧数据
		//输入参数： uchar rank：选择将要读的页；uchar *p_read_eep_data:帧读的数据指针；
		//输出参数： 无
		//返 回 值： 0:帧读数据校验OK；1：帧读数据校验Fail；
		//-----------------------------------------------------------------//
		
		bit Eeprom_Frame_Read(uchar page,uchar *p_read_eep_data)
		{	
				uint i = 0;
				uint j = 0;
				uchar check_sum = 0;
				uchar check1 = 0;
				uchar check2 = 0;
				uchar end = 0;
				for (i = 0; i < (1024/EEPROM_FRAM_LEN); i++)
				{
					check1 = Eeprom_Read_Byte(page,((i+1)*EEPROM_FRAM_LEN - 3));
					check2 = Eeprom_Read_Byte(page,((i+1)*EEPROM_FRAM_LEN - 2));
					end = Eeprom_Read_Byte(page,((i+1)*EEPROM_FRAM_LEN - 1));
					
					if((check1 != ~check2) && (end != 0XAE))
					{
							check_sum = 0;
							if(i != 0)
							{
								for(j = ((i-1)*EEPROM_FRAM_LEN);j < ((i)*EEPROM_FRAM_LEN);j++)
								{
										*(p_read_eep_data + (j-((i-1)*EEPROM_FRAM_LEN))) = Eeprom_Read_Byte(page,j);
										check_sum += *(p_read_eep_data + (j-((i-1)*EEPROM_FRAM_LEN)));
								}
								if(((*(p_read_eep_data + (EEPROM_FRAM_LEN-3))) == ~(*(p_read_eep_data + (EEPROM_FRAM_LEN-2)))) && ((*(p_read_eep_data + (EEPROM_FRAM_LEN-1))) == 0XAE))
								{
										return 0;//读校验OK
								}
								else
								{
										return 1;//读校验Fail
								}
							}
							else
							{
								for(j = 0;j < (EEPROM_FRAM_LEN);j++)
								{
										*(p_read_eep_data + j) = Eeprom_Read_Byte(page,j);
										check_sum += *(p_read_eep_data + j);
								}
								if(((*(p_read_eep_data + (EEPROM_FRAM_LEN-3))) = ~(*(p_read_eep_data + (EEPROM_FRAM_LEN-2)))) && ((*(p_read_eep_data + (EEPROM_FRAM_LEN-1))) != 0XAE))
								{
										return 0;//读校验OK
								}
								else
								{
										
										return 1;//读校验Fail
								}
							}
					}
					
					if(i == ((1024/EEPROM_FRAM_LEN-1)))
					{
							Eep_Erase_EN = 1;
						
							for(j = ((i-1)*EEPROM_FRAM_LEN);j < ((i)*EEPROM_FRAM_LEN);j++)
							{
									*(p_read_eep_data + (j-((i-1)*EEPROM_FRAM_LEN))) = Eeprom_Read_Byte(page,j);
									check_sum += *(p_read_eep_data + (j-((i-1)*EEPROM_FRAM_LEN)));
							}
							if(((*(p_read_eep_data + (EEPROM_FRAM_LEN-3))) == ~(*(p_read_eep_data + (EEPROM_FRAM_LEN-2)))) && ((*(p_read_eep_data + (EEPROM_FRAM_LEN-1))) == 0XAE))
							{
								
									return 0;//读校验OK
							}
							else
							{
									return 1;//读校验Fail
							}
					}
				}
				
				return 0;
		}
		#endif
		
		//-----------------------------------------------------------------//
		//函数名称： void Eeprom_Erase_Page(void)
		//函数功能： Eeprom页擦除
		//输入参数： 无
		//输出参数： 无
		//返 回 值： 无
		//-----------------------------------------------------------------//
		void Eeprom_Erase_Page(void)
		{
			#if ((IICS_EN == 1)||(TRACEMODE == 1)) 
			IICCON &= ~IIC_EN;//IIC工作使能关闭
			#endif
			EA = 0;//关总中断；
			
			REG_ADDR = 0x20;REG_DATA =  0;
			EEPROM_ERASE_TIMER_SET(4);//擦出时间选择(0~9)：EEP_SELECT = 0时，1ms~10ms(步进1ms)+0.13ms,EEP_SELECT = 1时，0~9:0.5ms~5ms(0.5)+0.065ms
			SPROG_ADDR_L = 0x00;
			SPROG_ADDR_H = 0x00;
			SPROG_ADDR_H &= ~(0x04);//选择要写的页
			
			SPROG_CMD = 0x96;
			
			_nop_();
			_nop_();
			_nop_();
			_nop_();
			SPROG_ADDR_L = 0x00;
			SPROG_ADDR_H = 0x00;
			#if ((IICS_EN == 1)||(TRACEMODE == 1))
			IICCON |= IIC_EN;//IIC工作使能
			#endif
			REG_ADDR = 0x00;REG_DATA =  0;
			EA = 1;//开总中断
		}
		
		
		//-----------------------------------------------------------------//
		//函数名称： void NVR_Erase_Page(uchar nvr)
		//函数功能： NVR_Erase_Page擦除,uchar nvr:3/4选择要擦除的NVR:3/4对应NVR3/4
		//输入参数： 无
		//输出参数： 无
		//返 回 值： 无
		//-----------------------------------------------------------------//
		void NVR_Erase_Page(uchar nvr)
		{
			#if ((IICS_EN == 1)||(TRACEMODE == 1)) 
			IICCON &= ~IIC_EN;//IIC工作使能关闭
			#endif
			EA = 0;//关总中断；
			REG_ADDR = 0x20;REG_DATA =  1;
			EEPROM_ERASE_TIMER_SET(9);//擦出时间选择(0~9)：EEP_SELECT = 0时，1ms~10ms(步进1ms)+0.13ms,EEP_SELECT = 1时，0~9:0.5ms~5ms(0.5)+0.065ms
			SPROG_ADDR_L = 0x00;
			if(nvr == 3)
			{
				SPROG_ADDR_H = 0x00;//NVR3
			}
			else
			{
				SPROG_ADDR_H = 0x04;//NVR4
			}

			SPROG_CMD = 0x96;
			_nop_();
			_nop_();
			_nop_();
			_nop_();
			SPROG_ADDR_L = 0x00;
			SPROG_ADDR_H = 0x00;
			REG_ADDR = 0;
			REG_DATA = 0;
			#if ((IICS_EN == 1)||(TRACEMODE == 1))
			IICCON |= IIC_EN;//IIC工作使能
			#endif
			EA = 1;//开总中断
		}
	
	//-----------------------------------------------------------------//
	//函数名称： bit Eeprom_Write_Byte(uchar page,uint addr,uchar write_byte)
	//函数功能： Eeprom写数据
	//输入参数： uchar rank：选择将要写入的页；uint addr:当前页对应的地址(0~1023)；uchar write_byte：将要写入的数据;uchar write_time:写操作时间选择：建议固定为7；(0-7)-(26,28,30,32,34,36,38,40)us
	//输出参数： 无
	//返 回 值： 0:写成功；1：写失败；
	//-----------------------------------------------------------------//
	
		
		bit Eeprom_Write_Byte(uchar page,uint addr,uchar write_byte)
		{	
			uint i = 0;
			bit Write_OK = 0;
			#if ((IICS_EN == 1)||(TRACEMODE == 1))
			IICCON &= ~IIC_EN;//IIC工作使能关闭
			#endif
			EA = 0;//关总中断；
			REG_ADDR = 0x20;REG_DATA =  0;
			SPROG_ADDR_L = 0x00;
			SPROG_ADDR_H = 0x00;
			SPROG_ADDR_H &= ~(0x04);//选择要写的页
			SPROG_ADDR_L = addr;
			SPROG_ADDR_H |= (addr>>8)&0x03;//选择要入地址
			SPROG_DATA = write_byte;//准备写入的数据
			
			SPROG_CMD = 0x69;
		
			_nop_();
			_nop_();
			_nop_();
			_nop_();
			SPROG_ADDR_L = 0x00;
			SPROG_ADDR_H = 0x00;
			#if ((IICS_EN == 1)||(TRACEMODE == 1)) 
			IICCON |= IIC_EN;//IIC工作使能
			#endif
			if(Eeprom_Read_Byte(page,addr)== write_byte)
			{
					Write_OK = 0;
			}
			else
			{
					Write_OK = 1;
			}
			REG_ADDR = 0x00;REG_DATA =  0;
			EA = 1;//开总中断
			return Write_OK;
				
		}
		
		//-----------------------------------------------------------------//
		//函数名称： bit Eeprom_Write_NBytes(uchar page,uint addr,uchar *write_data,uint length)
		//函数功能： Eeprom写length Bytes数据
		//输入参数： uchar rank：选择将要写入的页；uint addr:当前页对应的地址(0~1023)；uchar *write_data：
		//将要写入的数据;uint length(1~1024):从当前页第addr字节开始写入length个字节(length<= (1024-addr))；
		//uchar write_time:写操作时间选择：//默认固定为2，字节写时间固定23.5us
		//输出参数： 无
		//返 回 值： 0:写成功；1：写失败；
		//-----------------------------------------------------------------//
	
		bit Eeprom_Write_NBytes(uchar page,uint addr,uchar *write_data,uint length)
		{	
			uint i = 0;
			bit Write_OK = 0;
			for(i = 0;i < length;i++)
			{
					if(Eeprom_Write_Byte(page,addr+i,*(write_data+i))!= 0)
					{
							Write_OK = 1;
					}
			}
			return Write_OK;
				
		}
		
		//-----------------------------------------------------------------//
	//函数名称： bit NVR_Write_Byte(uchar nvr,uint addr,uchar write_byte)
	//函数功能： NVR写数据
	//输入参数： uchar rank：选择将要写入的页；uint addr:当前页对应的地址(0~511)；uchar write_byte：将要写入的数据;uchar write_time:写操作时间选择：建议固定为7；(0-7)-(26,28,30,32,34,36,38,40)us
	//输出参数： 无
	//返 回 值： 0:写成功；1：写失败；
	//-----------------------------------------------------------------//
	
		
		bit NVR_Write_Byte(uchar nvr,uint addr,uchar write_byte)
		{	
			uint i = 0;
			bit Write_OK = 0;
			#if ((IICS_EN == 1)||(TRACEMODE == 1))
			IICCON &= ~IIC_EN;//IIC工作使能关闭
			#endif
			EA = 0;//关总中断；
			REG_ADDR = 0x20;REG_DATA =  1;
			SPROG_ADDR_L = 0x00;
			SPROG_ADDR_H = 0x00;
			if(nvr == 3)
			{
					SPROG_ADDR_H &= (~0x04);//选择要写的页
			}
			if(nvr == 4)
			{
				
					SPROG_ADDR_H |= (0x04);//选择要写的页
			}
			SPROG_ADDR_L = addr;
			SPROG_ADDR_H |= (addr>>8)&0x01;//选择要入地址
			SPROG_DATA = write_byte;//准备写入的数据
			SPROG_CMD = 0x69;
			_nop_();
			_nop_();
			_nop_();
			_nop_();
			SPROG_ADDR_L = 0x00;
			SPROG_ADDR_H = 0x00;
			#if ((IICS_EN == 1)||(TRACEMODE == 1)) 
			IICCON |= IIC_EN;//IIC工作使能
			#endif
			if(NVR_Read_Byte(nvr,addr)== write_byte)
			{
					Write_OK = 0;
			}
			else
			{
					Write_OK = 1;
			}
			REG_ADDR = 0;
			REG_DATA = 0;
			EA = 1;//开总中断
			return Write_OK;
				
		}
		
		//-----------------------------------------------------------------//
		//函数名称： bit NVR_Write_NBytes(uchar nvr,uint addr,uchar *write_data,uint length)
		//函数功能： NVR写length Bytes数据
		//输入参数： uchar rank：选择将要写入的页；uint addr:当前页对应的地址(0~511)；uchar *write_data：
		//将要写入的数据;uint length(1~512):从当前页第addr字节开始写入length个字节(length<= (512-addr))；
		//uchar write_time:写操作时间选择：//默认固定为2，字节写时间固定23.5us
		//输出参数： 无
		//返 回 值： 0:写成功；1：写失败；
		//-----------------------------------------------------------------//
	
		bit NVR_Write_NBytes(uchar nvr,uint addr,uchar *write_data,uint length)
		{	
			uint i = 0;
			bit Write_OK = 0;
			for(i = 0;i < length;i++)
			{
					if(NVR_Write_Byte(nvr,addr+i,*(write_data+i))!= 0)
					{
							Write_OK = 1;
					}
			}
			return Write_OK;
				
		}
		
		
		
		
		//-----------------------------------------------------------------//
		//函数名称： uchar NVR_Read_Byte(uchar nvr,uint Byte_N)
		//函数功能： 读NVR数据
		//输入参数： uchar nvr：3/4选择将要读取的页:NVR3/NVR4；uint Byte_N:0~511：读取NVR页的第Byte_N字节;
		//输出参数： 无
		//返 回 值： 返回读NVR页的第Byte_N字节的内容；
		//-----------------------------------------------------------------//
		uchar NVR_Read_Byte(uchar nvr,uint Byte_N)
		{	

//			if(nvr == 3)
//			{
//				return CBYTE[0x4400+Byte_N];
//			}
//			else if(nvr == 4)
//			{
//				return CBYTE[0x4600+Byte_N];
//			}
			
			return CBYTE[0x4400+(nvr-3)*512+Byte_N];

		}
		
		//-----------------------------------------------------------------//
		//函数名称： uchar Eeprom_Read_Byte(uchar page,uint Byte_N)
		//函数功能： Eeprom读数据
		//输入参数： uchar page：选择将要读取的页；uint Byte_N：读取页的第Byte_N字节;
		//输出参数： 无
		//返 回 值： 返回读页的第Byte_N字节的内容；
		//-----------------------------------------------------------------//
		uchar Eeprom_Read_Byte(uchar page,uint Byte_N)
		{	
			uchar code *P_Rank;
			P_Rank = 0x3C00 - page*1024; 
			return (*(P_Rank + Byte_N));	
		}
#endif
