/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2023
File name	: api_eep.c
Author	 	: 
Version	 	: V0.0
Created Date	：2023/11/16
Function 	: 数据存储处理
Description	: none
***************************************************************************/
/*-------------------------------------------------------------------------/
Version Record:
Update List:
**------------------------------------------------------------------------*/

/*include---------------------------------------------------*/
#include "api_eep.h"
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/

/*Global Variable-------------------------------------------*/
uint8_t b_Eep_Erase_En = 0;		//flag.erase eeprom
uint8_t b_Data_Writer_En = 0;	//flag.writer eeprom

uint8_t Eep_Frame_num = 0;		//帧块.编号, 开机后会读取计算当前块位置，一直保持更新

/*Private Variable------------------------------------------*/

/*Function declare------------------------------------------*/
uint8_t Eeprom_Frame_Read(uint8_t *p_read_eep_data);	//Eeprom帧读取数据,并校验数据合法性
void Eeprom_Frame_Write(uint8_t *p_write_eep_data);		//Eeprom帧写入数据
void Eeprom_Writer_Protocol(uint8_t *p_write_eep_data);  //写数据协议

/*Function--------------------------------------------------*/
/*----------Start of program code----------*/

/*==========================================================================*/
/**
 * @function  : Eeprom_Frame_Read
 * @description: 从NVR中顺序查找最新的有效数据帧，读取并校验数据合法性
 * @detailed  : 
 *              1. 从第0帧开始遍历，检查帧头(0xAA)和帧尾(0x55)是否匹配
 *              2. 找到最后一个匹配的帧作为有效帧(磨损均衡机制：新数据写在后面)
 *              3. 读取有效帧全部数据，计算累加校验和并与存储的校验和比对
 *              4. 三重验证(帧头+帧尾+校验和)全部通过才认为数据有效
 * @param[in] : p_read_eep_data - 数据输出缓冲区指针(至少EEPROM_FRAM_LEN字节)
 * @return    : 0 - 未找到有效帧或校验失败
 *              1 - 成功读取有效数据帧
 * @note      : 全局变量Eep_Frame_num会被更新为找到的有效帧编号
 */
/*==========================================================================*/
uint8_t Eeprom_Frame_Read(uint8_t *p_read_eep_data)
{	
	uint8_t i = 0;
	uint8_t Check_sum = 0;
	uint8_t Ep_Code_Start1,Ep_Code_Start2,Ep_Code_Sum;	//暂存帧头,帧尾,校验和
	uint8_t Ep_Block_Num = 0;	// 记录最后一个有效帧的编号
	uint16_t Ep_Rank_addr = 0;	// 当前帧在NVR中的字节地址
	uint8_t Ep_Rank_Read = 0;	// 是否找到有效帧标志
	uint8_t b_Read_Ok = 0;			// 返回值：读取结果
	uint8_t Ep_nvr_page = C_PAGE_NVR_USER;	// NVR页号

	/*--- 第一步：从头到尾扫描，找到最后一个帧头帧尾匹配的帧 ---*/
	for (i=0;i<EEPROM_FRAM_NUM_MAX;i++)		
	{
		Ep_Rank_addr = (i*EEPROM_FRAM_LEN);						// 计算当前帧起始地址

		// 读取帧头、校验和、帧尾三个关键字段
		Ep_Code_Start1 = HAL_NVR_ReadByte(Ep_nvr_page,Ep_Rank_addr);				// 数据帧.帧头.校验码1
		Ep_Code_Sum = HAL_NVR_ReadByte(Ep_nvr_page,(Ep_Rank_addr+EEPROM_FRAM_LEN-2));		// 数据帧.倒数2.校验和
		Ep_Code_Start2 = HAL_NVR_ReadByte(Ep_nvr_page,(Ep_Rank_addr+EEPROM_FRAM_LEN-1));	// 数据帧.帧尾.校验码2
		
		if ((Ep_Code_Start1 == EE_STAR1_CODE) && (Ep_Code_Start2 == EE_STAR2_CODE))	// 判断.帧头&帧尾
		{
			Ep_Block_Num = i;			// 帧块符合条件.保存帧块编号
			Ep_Rank_Read = 1;			// 读取帧块有效
		}
		else
		{
			break;
		}
	}
	
	/*--- 第二步：对找到的有效帧进行完整读取和校验 ---*/
	if (Ep_Rank_Read == 1)		// 帧块.有效
	{
		Ep_Rank_Read = 0;
		
		Check_sum = 0;			// clr
		Ep_Rank_addr = (Ep_Block_Num * EEPROM_FRAM_LEN);				// 数据帧.取块地址
		Ep_Code_Start1 = HAL_NVR_ReadByte(Ep_nvr_page,Ep_Rank_addr);			// 数据帧.帧头.校验码1
		Ep_Code_Sum = HAL_NVR_ReadByte(Ep_nvr_page,(Ep_Rank_addr+EEPROM_FRAM_LEN-2));		// 数据帧.倒数2.校验和
		Ep_Code_Start2 = HAL_NVR_ReadByte(Ep_nvr_page,(Ep_Rank_addr+EEPROM_FRAM_LEN-1));	// 数据帧.帧尾.校验码2
		
		// 逐字节读取数据区(不含帧头、校验和、帧尾)，同时累加校验
		for (i=1;i<(EEPROM_FRAM_LEN-2);i++)			// 读取1帧数据.(不包含:帧头/checksum/帧尾)
		{
			p_read_eep_data[i] = HAL_NVR_ReadByte(Ep_nvr_page,(Ep_Rank_addr+i));	// 读取1byte数据
			Check_sum += p_read_eep_data[i];		// 累加和.计算
		}
		
		// 填充帧头、校验和、帧尾到输出缓冲区
		p_read_eep_data[0] = Ep_Code_Start1;
		p_read_eep_data[EEPROM_FRAM_LEN - 2] = Ep_Code_Sum;
		p_read_eep_data[EEPROM_FRAM_LEN - 1] = Ep_Code_Start2;
		
		if ((Ep_Code_Start1 == EE_STAR1_CODE) && (Ep_Code_Start2 == EE_STAR2_CODE) && (Check_sum == Ep_Code_Sum))	// 判断.数据合法性.帧头&帧尾&checksum
		{
			Eep_Frame_num = Ep_Block_Num;	// 取帧块.编号
			b_Read_Ok = 1;
		}
		else
		{
			b_Read_Ok = 0;
		}
	}
	else			// 帧块.无效
	{
		b_Read_Ok = 0;
	}	
	
	return b_Read_Ok;
}

//==============================================================================//
/*
 *@Function		: void Eeprom_Frame_Write(uint8_t *p_write_eep_data)
 *@Description	: Eeprom帧写入数据
 *@Detailed		: 将第0页512字节划分成n个帧,按帧写入数据
 *@param in		: *p_write_eep_data
 *@param		: [*p_write_eep_data]:读取数据暂存帧的数据指针
 *@return		: none
 */
//==============================================================================//
void Eeprom_Frame_Write(uint8_t *p_write_eep_data)
{
	uint8_t i = 0;
	uint8_t Check_sum = 0;
	uint8_t Ep_Code_Start1,Ep_Code_Start2,Ep_Code_Sum;	// 暂存帧头,帧尾,校验和
	uint8_t Ep_Block_Num = 0;	// 数据块.编号
	uint16_t Ep_Rank_addr = 0;	// 帧块.地址
	uint32_t Ep_u32_wr_data = 0;	// 写入.数据
	uint8_t Ep_wr_pos = 0;			// 写入.位置 [0~3]
	uint8_t Ep_wr_word_ptr = 0;		// 写入.指针
	uint8_t Ep_nvr_page = C_PAGE_NVR_USER;	// NVR.访问页数
	
	Check_sum = 0;							//clr
	Ep_Block_Num = Eep_Frame_num;					// 数据帧.取帧编号
	Ep_Rank_addr = (Ep_Block_Num * EEPROM_FRAM_LEN);// 数据帧.取块地址
	Ep_Code_Start1 = EE_STAR1_CODE;					// 数据帧.帧头.校验码1.赋值
	Ep_Code_Sum = Check_sum;						// 数据帧.倒数2.校验和.等待计算
	Ep_Code_Start2 = EE_STAR2_CODE;					// 数据帧.帧尾.校验码2.赋值
  
	p_write_eep_data[0] = Ep_Code_Start1;	// 传送.帧头
	Ep_u32_wr_data = (uint32_t) (p_write_eep_data[0] << (Ep_wr_pos * 8));	// 拼接->1word
	Ep_wr_pos ++;
	
	// 从第二个字节开始
	for (i=1;i<(EEPROM_FRAM_LEN-2);i++)				// 写入1帧数据.(不包含:checksum/帧尾)
	{
		Ep_u32_wr_data += (uint32_t) (p_write_eep_data[i] << (Ep_wr_pos * 8));	// 拼接->1word
		Ep_wr_pos ++;
		// 每凑满4字节(1 Word)执行一次NVR写入
		if (Ep_wr_pos > 3)
		{// 拼接.4bytes->1word
			Ep_wr_pos = 0;
			
			HAL_FLASH_NVRWrite(Ep_nvr_page,((Ep_Rank_addr>>2)+Ep_wr_word_ptr),Ep_u32_wr_data);	// 写入.1word
			Ep_u32_wr_data = 0;
			Ep_wr_word_ptr ++;
		}
		
		Check_sum += p_write_eep_data[i];		// 累加和.计算
	} 
    Ep_Code_Sum = Check_sum;	// 更新校验和
	
	p_write_eep_data[EEPROM_FRAM_LEN-2] = Ep_Code_Sum;		// 数组.数据校验和
	p_write_eep_data[EEPROM_FRAM_LEN-1] = Ep_Code_Start2;	// 数组.数据帧尾
	
	Ep_u32_wr_data += (uint32_t) (p_write_eep_data[EEPROM_FRAM_LEN-2] << (Ep_wr_pos * 8));	// 拼接->1word
	Ep_wr_pos ++;
	
	Ep_u32_wr_data += (uint32_t) (p_write_eep_data[EEPROM_FRAM_LEN-1] << (Ep_wr_pos * 8));	// 拼接->1word
	Ep_wr_pos ++;
	
	// 写入最后一个Word(可能包含校验和+帧尾)
	HAL_FLASH_NVRWrite(Ep_nvr_page,((Ep_Rank_addr>>2)+Ep_wr_word_ptr),Ep_u32_wr_data);	// 写入.1word   	
}

//==============================================================================//
/*
*@Function	: Eeprom_Writer_Protocol
*@Description	: Eeprom写入数据处理
*@Detailed	: 将第0页1024字节划分成n个帧,按帧写入数据
*@param in	: *p_write_eep_data
*@param		: [*p_write_eep_data]:待写入帧的数据指针
*@return	: none
*/
//==============================================================================//
void Eeprom_Writer_Protocol(uint8_t *p_write_eep_data)
{
	uint8_t Ep_nvr_page = C_PAGE_NVR_USER;	// NVR.访问页数
	/*------帧块.编号.处理------*/
	
	/*------写入数据------*/
	if (b_Data_Writer_En)
	{
		Eep_Frame_num ++;				// 指向下一帧块.编号.待写入
    	if (Eep_Frame_num >= EEPROM_FRAM_NUM_MAX)  // 帧块.编号已满or溢出
		{
			b_Eep_Erase_En = 1;			// 擦除整页
			Eep_Frame_num = 0;			// clr			
		}
	}
	
	/*------擦除数据------*/
	if (b_Eep_Erase_En)
	{
		b_Eep_Erase_En = 0;
		HAL_FLASH_NVRErase(Ep_nvr_page);	// erase page data
		Eep_Frame_num = 0;		//clr
	}
	
	/* 正常写入，块数据 */
	if (b_Data_Writer_En)
	{
		b_Data_Writer_En = 0;
		Eeprom_Frame_Write(p_write_eep_data);	// write 1 frame data		
	}
}

/*----------End of program code----------*/
