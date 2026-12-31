/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2021
File name	: api_eep.c
Author	 	: 黄小岩
Version	 	: V0.0
Created Date	：2021/02/26
Function 	: 数据存储处理
Description	: none
***************************************************************************/
/*-------------------------------------------------------------------------/
Version Record:
Update List:	V0.0 2021/02/26 (黄小岩)
1.初始模板版本创建.
**------------------------------------------------------------------------*/

/*include---------------------------------------------------*/
#include "..\USER_HALL\inc\api_eep.h"
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/

/*Global Variable-------------------------------------------*/
bit b_Eep_Erase_En = 0;		//flag.erase eeprom
bit b_Data_Writer_En = 0;	//flag.writer eeprom

xdata uint16_t Eep_Frame_num = 0;		//帧块.编号

/*Private Variable------------------------------------------*/


/*Function declare------------------------------------------*/
bit Eeprom_Frame_Read(uint8_t page,uint8_t *p_read_eep_data);	//Eeprom帧读取数据,并校验数据合法性
void Eeprom_Frame_Write(uint8_t *p_write_eep_data);		//Eeprom帧写入数据
void Eeprom_Writer_Protocol(uint8_t *p_write_eep_data);		//Eeprom写入数据处理

/*Function--------------------------------------------------*/
/*----------Start of program code----------*/

//==============================================================================//
/*
*@Function	: Eeprom_Frame_Read
*@Description	: Eeprom帧读取数据,并校验数据合法性
*@Detailed	: 将第0页1024字节划分成n个帧,按帧读取数据 (只校验当前帧的数据合法性)
*@param in	: page,*p_read_eep_data
*@param		: [page]:eepromo页数;[*p_read_eep_data]:帧读的数据指针
*@return	: [b_Read_Ok]:0-帧读取数据失败;1-帧读取数据成功
*/
//==============================================================================//
bit Eeprom_Frame_Read(uint8_t page,uint8_t *p_read_eep_data)
{	
	xdata uint16_t i = 0;
	xdata uint8_t Check_sum = 0;
	xdata uint8_t Ep_Code_Start1,Ep_Code_Start2,Ep_Code_Sum;	//暂存帧头,帧尾,校验和
	xdata uint16_t Ep_Block_Num = 0;	//数据块.编号
	xdata uint16_t Ep_Rank_addr = 0;	//帧块.地址
	xdata uint8_t Ep_Rank_Read = 0;		//读取帧块有效
	bit b_Read_Ok = 0;			//flag.读取.有效
	
	for (i=0;i<EEPROM_FRAM_NUM_MAX;i++)		//从头到尾查询有效帧块数
	{
		Ep_Rank_addr = (i*EEPROM_FRAM_LEN);						//数据帧.取块地址
		Ep_Code_Start1 = Eeprom_Read_Byte(page,Ep_Rank_addr);				//数据帧.帧头.校验码1
		Ep_Code_Sum = Eeprom_Read_Byte(page,(Ep_Rank_addr+EEPROM_FRAM_LEN-2));		//数据帧.倒数2.校验和
		Ep_Code_Start2 = Eeprom_Read_Byte(page,(Ep_Rank_addr+EEPROM_FRAM_LEN-1));	//数据帧.帧尾.校验码2
		
		if ((Ep_Code_Start1 == EE_STAR1_CODE) && (Ep_Code_Start2 == EE_STAR2_CODE))	//判断.帧头&帧尾
		{
			Ep_Block_Num = i;			//帧块符合条件.保存帧块编号
			Ep_Rank_Read = 1;			//读取帧块有效
		}
		else
		{
			break;
		}
	}
	
	if (Ep_Rank_Read == 1)		//帧块.有效
	{
		Ep_Rank_Read = 0;
		
		Check_sum = 0;									//clr
		Ep_Rank_addr = (Ep_Block_Num * EEPROM_FRAM_LEN);				//数据帧.取块地址
		Ep_Code_Start1 = Eeprom_Read_Byte(page,Ep_Rank_addr);				//数据帧.帧头.校验码1
		Ep_Code_Sum = Eeprom_Read_Byte(page,(Ep_Rank_addr+EEPROM_FRAM_LEN-2));		//数据帧.倒数2.校验和
		Ep_Code_Start2 = Eeprom_Read_Byte(page,(Ep_Rank_addr+EEPROM_FRAM_LEN-1));	//数据帧.帧尾.校验码2
		
		for(i=1;i<(EEPROM_FRAM_LEN-2);i++)			//读取1帧数据.(不包含:帧头/checksum/帧尾)
		{
			*(p_read_eep_data + i) = Eeprom_Read_Byte(page,(Ep_Rank_addr+i));	//读取1byte数据
			Check_sum += *(p_read_eep_data + i);		//累加和.计算
		}
		
		*(p_read_eep_data + 0) = Ep_Code_Start1;
		*(p_read_eep_data + EEPROM_FRAM_LEN - 2) = Ep_Code_Sum;
		*(p_read_eep_data + EEPROM_FRAM_LEN - 1) = Ep_Code_Start2;
		
		if ((Ep_Code_Start1 == EE_STAR1_CODE) && (Ep_Code_Start2 == EE_STAR2_CODE) && (Check_sum == Ep_Code_Sum))	//判断.数据合法性.帧头&帧尾&checksum
		{
			Eep_Frame_num = Ep_Block_Num;	//取帧块.编号
			b_Read_Ok = TRUE;
		}
		else
		{
			b_Read_Ok = FALSE;
		}
	}
	else				//帧块.无效
	{
		b_Read_Ok = FALSE;
	}
	
	return b_Read_Ok;
}
//==============================================================================//
/*
*@Function	: Eeprom_Frame_Write
*@Description	: Eeprom帧写入数据
*@Detailed	: 将第0页1024字节划分成n个帧,按帧写入数据
*@param in	: *p_write_eep_data
*@param		: [*p_write_eep_data]:读取数据暂存帧的数据指针
*@return	: none
*/
//==============================================================================//
void Eeprom_Frame_Write(uint8_t *p_write_eep_data)
{
	xdata uint16_t i = 0;
	xdata uint8_t Check_sum = 0;
	xdata uint8_t Ep_Code_Start1,Ep_Code_Start2,Ep_Code_Sum;	//暂存帧头,帧尾,校验和
	xdata uint16_t Ep_Block_Num = 0;	//数据块.编号
	xdata uint16_t Ep_Rank_addr = 0;	//帧块.地址
	
	Check_sum = 0;							//clr
	Ep_Block_Num = Eep_Frame_num;					//数据帧.取帧编号
	Ep_Rank_addr = (Ep_Block_Num * EEPROM_FRAM_LEN);		//数据帧.取块地址
	Ep_Code_Start1 = EE_STAR1_CODE;					//数据帧.帧头.校验码1.赋值
	Ep_Code_Sum = Check_sum;					//数据帧.倒数2.校验和.等待计算
	Ep_Code_Start2 = EE_STAR2_CODE;					//数据帧.帧尾.校验码2.赋值
	
	
	
	for(i=1;i<(EEPROM_FRAM_LEN-2);i++)			//写入1帧数据.(不包含:checksum/帧尾)
	{
		Eeprom_Write_Byte((Ep_Rank_addr+i),*(p_write_eep_data+i));	//写入1byte数据
		Check_sum += *(p_write_eep_data + i);		//累加和.计算
	}
	
	Ep_Code_Sum = Check_sum;	//更新校验和
	(*(p_write_eep_data+0)) = Ep_Code_Start1;			//数组.数据帧头
	(*(p_write_eep_data+EEPROM_FRAM_LEN-2)) = Ep_Code_Sum;		//数组.数据校验和
	(*(p_write_eep_data+EEPROM_FRAM_LEN-1)) = Ep_Code_Start2;	//数组.数据帧尾
	
	Eeprom_Write_Byte((Ep_Rank_addr),Ep_Code_Start1);			//写入.帧头 (已整帧写入)
	Eeprom_Write_Byte((Ep_Rank_addr+EEPROM_FRAM_LEN-2),Ep_Code_Sum);	//写入.校验和
	Eeprom_Write_Byte((Ep_Rank_addr+EEPROM_FRAM_LEN-1),Ep_Code_Start2);	//写入.帧尾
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
	/*------帧块.编号.处理------*/
	if (b_Data_Writer_En)
	{
		Eep_Frame_num ++;				//指向下一帧块.编号.待写入
		
		if (Eep_Frame_num >= EEPROM_FRAM_NUM_MAX)	//帧块.编号已满or溢出
		{
			b_Eep_Erase_En = 1;			//擦除整页
			Eep_Frame_num = 0;			//clr
		}
	}
	
	/*------擦除数据------*/
	if (b_Eep_Erase_En)
	{
		b_Eep_Erase_En = 0;
		Eeprom_Erase_Page();		//erase page data
		Eep_Frame_num = 0;		//clr
	}
	
	/*------写入数据------*/
	if (b_Data_Writer_En)
	{
		b_Data_Writer_En = 0;
		Eeprom_Frame_Write(p_write_eep_data);	//write 1 frame data
	}
}

/*----------End of program code----------*/
