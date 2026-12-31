//*********************************************************************************************************************************************	
// FileName  : .c
// Project   : 
// Author    : Chen Jia Sheng
//*********************************************************************************************************************************************	
//RFID卡：协议为通用协议 14443A
//本方案为SPI通信
//*********************************************************************************************************************************************	
#include "User_HAL/User_HAL_H/00_User_HAL.h"
#include "User_APP/User_APP_H/00_User_APP.h"
//*********************************************************************************************************************************************	
#if RFID_EN	
//*********************************************************************************************************************************************	
xdata unsigned char MimaKEY [6] = {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};
//*********************************************************************************************************************************************	
xdata unsigned char MashineOld;
xdata unsigned char Mashine;

xdata unsigned char Count5Time ;
xdata unsigned char Second5S_RFID;

//*********************************************************************************************************************************************	
xdata unsigned char ucComMF522Buf [ MAXRLEN ]; 					//因bank0的数据不够用，局部变更为全局变量  通用
xdata unsigned char uc; 																//因bank0的数据不够用，局部变更为全局变量  通用
xdata unsigned long ulLen;															//因bank0的数据不够用，局部变更为全局变量  通用
xdata unsigned long ulLen1;															//因bank0的数据不够用，局部变更为全局变量  通用
xdata unsigned long ulLen2;															//因bank0的数据不够用，局部变更为全局变量  通用
xdata unsigned long ulLen3;															//因bank0的数据不够用，局部变更为全局变量  通用
xdata unsigned long ulLen4;															//因bank0的数据不够用，局部变更为全局变量  通用
xdata unsigned long ulLen5;															//因bank0的数据不够用，局部变更为全局变量  通用
xdata unsigned long ulLen6;															//因bank0的数据不够用，局部变更为全局变量  通用
xdata unsigned long ulLen7;															//因bank0的数据不够用，局部变更为全局变量  通用
xdata unsigned char ucIrqEn   = 0x00;										//因bank0的数据不够用，局部变更为全局变量  通用
xdata unsigned char ucWaitFor = 0x00;										//因bank0的数据不够用，局部变更为全局变量  通用
xdata unsigned char ucLastBits;													//因bank0的数据不够用，局部变更为全局变量  通用
xdata unsigned char ucN1;																//因bank0的数据不够用，局部变更为全局变量  通用
xdata unsigned char uc1, ucN2;													//因bank0的数据不够用，局部变更为全局变量  通用
xdata unsigned char ucSnr_check = 0;										//因bank0的数据不够用，局部变更为全局变量  通用
xdata unsigned char ucArray_ID [ MAXRLEN ] = { 0 };			//因bank0的数据不够用，局部变更为全局变量  通用
xdata unsigned char ucArray_ID1[ MAXRLEN ] = { 0 };			//因bank0的数据不够用，局部变更为全局变量  通用

//*********************************************************************************************************************************************
bit F_RFID_Find = 0;  
bit F_RFID_Life;
bit F_RFID_First;
bit F_RFID_OK ;
bit F_ShangBao_Life;		//<=5%上报
//*********************************************************************************************************************************************
bit F_EE_RFID;

//*********************************************************************************************************************************************	
// * 函数名：ReadRawRC
// * 描述  ：读RC522寄存器
// * 输入  ：ucAddress，寄存器地址
// * 返回  : 寄存器的当前值
// * 调用  ：内部调用
//*********************************************************************************************************************************************	
unsigned char ReadRawRC (unsigned char ucAddress )
{
	unsigned char ucAddr, ucReturn;
	
	
	ucAddr = ( ( ucAddress << 1 ) & 0x7E ) | 0x80;
	
	RFID_CSEnable();
	
	SPI_SendByte ( ucAddr );
	
	ucReturn = SPI_ReadByte ();
	
	RFID_CSDisable();
	
	
	return ucReturn;
	
}

//*********************************************************************************************************************************************	
// * 函数名：WriteRawRC
// * 描述  ：写RC522寄存器
// * 输入  ：ucAddress，寄存器地址
// *         ucValue，写入寄存器的值
// * 返回  : 无
// * 调用  ：内部调用
//*********************************************************************************************************************************************	
void WriteRawRC (unsigned char ucAddress,unsigned char ucValue )
{  
	unsigned char ucAddr;
	
	
	ucAddr = ( ucAddress << 1 ) & 0x7E;
	
	RFID_CSEnable();
	
	SPI_SendByte ( ucAddr );
	
	SPI_SendByte ( ucValue );
	
	RFID_CSDisable();	

	
}

//*********************************************************************************************************************************************	
// * 函数名：SetBitMask
// * 描述  ：对RC522寄存器置位
// * 输入  ：ucReg，寄存器地址
// *         ucMask，置位值
// * 返回  : 无
// * 调用  ：内部调用
//*********************************************************************************************************************************************	
void SetBitMask (unsigned char ucReg,unsigned char ucMask )  
{
    unsigned char ucTemp;
	
	
    ucTemp = ReadRawRC ( ucReg );
	
    WriteRawRC ( ucReg, ucTemp | ucMask );         // set bit mask
		
}

//*********************************************************************************************************************************************	
// * 函数名：ClearBitMask
// * 描述  ：对RC522寄存器清位
// * 输入  ：ucReg，寄存器地址
// *         ucMask，清位值
// * 返回  : 无
// * 调用  ：内部调用
//*********************************************************************************************************************************************	
void ClearBitMask (unsigned char ucReg,unsigned char ucMask )  
{
    unsigned char ucTemp;
	
	
    ucTemp = ReadRawRC ( ucReg );
	
    WriteRawRC ( ucReg, ucTemp & ( ~ ucMask) );  // clear bit mask
	
	
}

//*********************************************************************************************************************************************	
// * 函数名：PcdAntennaOn
// * 描述  ：开启天线 
// * 输入  ：无
// * 返回  : 无
// * 调用  ：内部调用
//*********************************************************************************************************************************************	
void PcdAntennaOn (void)
{
    unsigned char uc;
	
	
    uc = ReadRawRC (TxControlReg);
	
    if (!( uc & 0x03 ))
		{
			SetBitMask(TxControlReg, 0x03);
		}
		
}
//*********************************************************************************************************************************************	
// * 函数名：PcdAntennaOff
// * 描述  ：关闭天线 
// * 输入  ：无
// * 返回  : 无
// * 调用  ：内部调用
//*********************************************************************************************************************************************	
void PcdAntennaOff ( void )
{
  ClearBitMask ( TxControlReg, 0x03 );

}


//*********************************************************************************************************************************************	
// * 函数名：PcdReset
// * 描述  ：复位RC522 
// * 输入  ：无
// * 返回  : 无
// * 调用  ：外部调用
//*********************************************************************************************************************************************	
void PcdReset ( void )
{

	RFID_ResetDisable();
	
	NOP(11);
	
	RFID_ResetEnable();
	
	NOP(11);
	
	RFID_ResetDisable();
	
	NOP(11);
	
	WriteRawRC ( CommandReg, 0x0F );
	
	while ( ReadRawRC ( CommandReg ) & 0x10 );
	
	NOP(11);
	
  WriteRawRC ( ModeReg, 0x3D );            //定义发送和接收常用模式 和Mifare卡通讯，CRC初始值0x6363
	
  WriteRawRC ( TReloadRegL, 30 );          //16位定时器低位    
	WriteRawRC ( TReloadRegH, 0 );			     //16位定时器高位
	
  WriteRawRC ( TModeReg, 0x8D );				   //定义内部定时器的设置
	
  WriteRawRC ( TPrescalerReg, 0x3E );			 //设置定时器分频系数
	
	WriteRawRC ( TxAutoReg, 0x40 );				   //调制发送信号为100%ASK	
	

}



//*********************************************************************************************************************************************	
// * 函数名：M500PcdConfigISOType
// * 描述  ：设置RC522的工作方式
// * 输入  ：ucType，工作方式
// * 返回  : 无
// * 调用  ：外部调用
//*********************************************************************************************************************************************	
void M500PcdConfigISOType (unsigned char ucType )
{
	if ( ucType == 'A')                     //ISO14443_A
  {
		ClearBitMask ( Status2Reg, 0x08 );
		
    WriteRawRC ( ModeReg, 0x3D );//3F
		
		WriteRawRC ( RxSelReg, 0x86 );//84
		
		WriteRawRC( RFCfgReg, 0x7F );   //4F
		
		WriteRawRC( TReloadRegL, 30 );//tmoLength);// TReloadVal = 'h6a =tmoLength(dec) 
		
		WriteRawRC ( TReloadRegH, 0 );
		
		WriteRawRC ( TModeReg, 0x8D );
		
		WriteRawRC ( TPrescalerReg, 0x3E );
		
		NOP(22);
		
		PcdAntennaOn ();//开天线
		
   }
	 
}

//*********************************************************************************************************************************************	
// * 函数名：PcdComMF522
// * 描述  ：通过RC522和ISO14443卡通讯
// * 输入  ：ucCommand，RC522命令字
// *         pInData，通过RC522发送到卡片的数据
// *         ucInLenByte，发送数据的字节长度
// *         pOutData，接收到的卡片返回数据
// *         pOutLenBit，返回数据的位长度
// * 返回  : 状态值
// *         = MI_OK，成功
// * 调用  ：内部调用             PcdComMF522 ( PCD_AUTHENT, ucComMF522Buf, 12, ucComMF522Buf, & ulLen4 )
//*********************************************************************************************************************************************	
char PcdComMF522 (unsigned char ucCommand,unsigned char * pInData,unsigned char ucInLenByte,unsigned char * pOutData,unsigned long * pOutLenBit )		
{
    char cStatus = MI_ERR;
    unsigned char  ucIrqEn   = 0x00;
    unsigned char  ucWaitFor = 0x00;
    unsigned char  ucLastBits;
    unsigned char  ucN;
//		unsigned long  ulLen1;			//转固定 XDATA
	
		ucIrqEn   = 0x00;
		ucWaitFor = 0x00;
	
    switch ( ucCommand )
    {
       case PCD_AUTHENT:		//Mifare认证
          ucIrqEn   = 0x12;		//允许错误中断请求ErrIEn  允许空闲中断IdleIEn
          ucWaitFor = 0x10;		//认证寻卡等待时候 查询空闲中断标志位
          break;
			 
       case PCD_TRANSCEIVE:		//接收并发送 发送接收
          ucIrqEn   = 0x77;		//允许TxIEn RxIEn IdleIEn LoAlertIEn ErrIEn TimerIEn
          ucWaitFor = 0x30;		//寻卡等待时候 查询接收中断标志位与 空闲中断标志位
          break;
			 
       default:
         break;
			 
    }
   
    WriteRawRC ( ComIEnReg, ucIrqEn | 0x80 );		//IRqInv置位管脚IRQ与Status1Reg的IRq位的值相反 
    ClearBitMask ( ComIrqReg, 0x80 );						//Set1该位清零时，CommIRqReg的屏蔽位清零
    WriteRawRC ( CommandReg, PCD_IDLE );				//写空闲命令
    SetBitMask ( FIFOLevelReg, 0x80 );					//置位FlushBuffer清除内部FIFO的读和写指针以及ErrReg的BufferOvfl标志位被清除
    
    for ( ulLen1 = 0; ulLen1 < ucInLenByte; ulLen1 ++ )
		  WriteRawRC ( FIFODataReg, pInData [ ulLen1 ] ); //写数据进FIFOdata
			
    WriteRawRC ( CommandReg, ucCommand );				//写命令
   
    
    if ( ucCommand == PCD_TRANSCEIVE )
			SetBitMask(BitFramingReg,0x80);  					//StartSend置位启动数据发送 该位与收发命令使用时才有效
    
    ulLen1 = 1000;//根据时钟频率调整，操作M1卡最大等待时间25ms
		
    do 														//认证 与寻卡等待时间	
    {
         ucN = ReadRawRC ( ComIrqReg );							//查询事件中断
         ulLen1 --;
    } while ( ( ulLen1 != 0 ) && ( ! ( ucN & 0x01 ) ) && ( ! ( ucN & ucWaitFor ) ) );		//退出条件i=0,定时器中断，与写空闲命令
		
    ClearBitMask ( BitFramingReg, 0x80 );					//清理允许StartSend位
		
    if ( ulLen1 != 0 )
    {
			if ( ! ( ReadRawRC ( ErrorReg ) & 0x1B ) )			//读错误标志寄存器BufferOfI CollErr ParityErr ProtocolErr
			{
				cStatus = MI_OK;
				
				if ( ucN & ucIrqEn & 0x01 )					//是否发生定时器中断
				  cStatus = MI_NOTAGERR;   
					
				if ( ucCommand == PCD_TRANSCEIVE )
				{
					ucN = ReadRawRC ( FIFOLevelReg );			//读FIFO中保存的字节数
					
					ucLastBits = ReadRawRC ( ControlReg ) & 0x07;	//最后接收到得字节的有效位数
					
					if ( ucLastBits )
						* pOutLenBit = ( ucN - 1 ) * 8 + ucLastBits;   	//N个字节数减去1（最后一个字节）+最后一位的位数 读取到的数据总位数
					else
						* pOutLenBit = ucN * 8;   					//最后接收到的字节整个字节有效
					
					if ( ucN == 0 )		
            ucN = 1;    
					
					if ( ucN > MAXRLEN )
						ucN = MAXRLEN;   
					
					for ( ulLen1 = 0; ulLen1 < ucN; ulLen1 ++ )
					  pOutData [ ulLen1 ] = ReadRawRC ( FIFODataReg );   
					
					}
					
      }
			
			else
				cStatus = MI_ERR;   
			
    }
   
   SetBitMask ( ControlReg, 0x80 );           // stop timer now
   WriteRawRC ( CommandReg, PCD_IDLE ); 
		 
		
   return cStatus;
		
		
}

//*********************************************************************************************************************************************	
// * 函数名：PcdRequest
// * 描述  ：寻卡
// * 输入  ：ucReq_code，寻卡方式
// *                     = 0x52，寻感应区内所有符合14443A标准的卡
// *                     = 0x26，寻未进入休眠状态的卡
// *         pTagType，卡片类型代码
// *                   = 0x4400，Mifare_UltraLight
// *                   = 0x0400，Mifare_One(S50)
// *                   = 0x0200，Mifare_One(S70)
// *                   = 0x0800，Mifare_Pro(X))
// *                   = 0x4403，Mifare_DESFire
// * 返回  : 状态值
// *         = MI_OK，成功
// * 调用  ：外部调用
//*********************************************************************************************************************************************	
char PcdRequest (unsigned char ucReq_code,unsigned char * pTagType )
{
   char cStatus;  
//	 unsigned char ucComMF522Buf [ MAXRLEN ];
//   unsigned long ulLen;			//转固定 XDATA
	

   ClearBitMask ( Status2Reg, 0x08 );	//清理指示MIFARECyptol单元接通以及所有卡的数据通信被加密的情况
   WriteRawRC ( BitFramingReg, 0x07 );	//	发送的最后一个字节的 七位   不启动发送数据
   SetBitMask ( TxControlReg, 0x03 );	//TX1,TX2管脚的输出信号传递经发送调制的13.56的能量载波信号

   ucComMF522Buf [ 0 ] = ucReq_code;		//存入 卡片命令字

   cStatus = PcdComMF522 ( PCD_TRANSCEIVE,	ucComMF522Buf, 1, ucComMF522Buf, & ulLen );	//寻卡  
  
   if ( ( cStatus == MI_OK ) && ( ulLen == 0x10 ) )	//寻卡成功返回卡类型 
   {    
       * pTagType = ucComMF522Buf [ 0 ];
       * ( pTagType + 1 ) = ucComMF522Buf [ 1 ];
   }
	 
   else
     cStatus = MI_ERR;

   
   return cStatus;
	 
	 
}



//*********************************************************************************************************************************************	
// * 函数名：PcdAnticoll
// * 描述  ：防冲撞
// * 输入  ：pSnr，卡片序列号，4字节
// * 返回  : 状态值
// *         = MI_OK，成功
// * 调用  ：外部调用
//*********************************************************************************************************************************************	
char PcdAnticoll (unsigned char * pSnr )
{
    char cStatus;
    unsigned char uc;
//		unsigned char ucComMF522Buf [ MAXRLEN ];
//	  unsigned long ulLen2;
    
		ucSnr_check = 0;
    ClearBitMask ( Status2Reg, 0x08 );		//清MFCryptol On位 只有成功执行MFAuthent命令后，该位才能置位
    WriteRawRC ( BitFramingReg, 0x00);		//清理寄存器 停止收发
    ClearBitMask ( CollReg, 0x80 );			//清ValuesAfterColl所有接收的位在冲突后被清除
   
    ucComMF522Buf [ 0 ] = 0x93;	//卡片防冲突命令
    ucComMF522Buf [ 1 ] = 0x20;
   
    cStatus = PcdComMF522 ( PCD_TRANSCEIVE, ucComMF522Buf, 2, ucComMF522Buf, & ulLen2);//与卡片通信
	
    if ( cStatus == MI_OK)		//通信成功
    {
			for ( uc = 0; uc < 4; uc ++ )
			{
         * ( pSnr + uc )  = ucComMF522Buf [ uc ];			//读出UID
         ucSnr_check ^= ucComMF522Buf [ uc ];
      }
			
      if ( ucSnr_check != ucComMF522Buf [ uc ] )
				cStatus = MI_ERR;    
				 
    }
    
    SetBitMask ( CollReg, 0x80 );
		
		
    return cStatus;	
		
}


//*********************************************************************************************************************************************	
// * 函数名：CalulateCRC
// * 描述  ：用RC522计算CRC16
// * 输入  ：pIndata，计算CRC16的数组
// *         ucLen，计算CRC16的数组字节长度
// *         pOutData，存放计算结果存放的首地址
// * 返回  : 无
// * 调用  ：内部调用
//*********************************************************************************************************************************************	
void CalulateCRC (unsigned char * pIndata,unsigned char ucLen,unsigned char * pOutData )
{

    ClearBitMask(DivIrqReg,0x04);
	
    WriteRawRC(CommandReg,PCD_IDLE);
	
    SetBitMask(FIFOLevelReg,0x80);
	
    for ( uc1 = 0; uc1 < ucLen; uc1 ++)
	    WriteRawRC ( FIFODataReg, * ( pIndata + uc1 ) );   

    WriteRawRC ( CommandReg, PCD_CALCCRC );
	
    uc1 = 0xFF;
	
    do 
    {
        ucN2 = ReadRawRC ( DivIrqReg );
        uc1 --;
    } while ( ( uc1 != 0 ) && ! ( ucN2 & 0x04 ) );
		
    pOutData [ 0 ] = ReadRawRC ( CRCResultRegL );
    pOutData [ 1 ] = ReadRawRC ( CRCResultRegM );
		
		
}


//*********************************************************************************************************************************************	
// * 函数名：PcdSelect
// * 描述  ：选定卡片
// * 输入  ：pSnr，卡片序列号，4字节
// * 返回  : 状态值
// *         = MI_OK，成功
// * 调用  ：外部调用
//*********************************************************************************************************************************************	
char PcdSelect (unsigned char  * pSnr )
{
    char ucN;
    unsigned char  uc;

//    unsigned long  ulLen3;    
    
    ucComMF522Buf [ 0 ] = PICC_ANTICOLL1;
    ucComMF522Buf [ 1 ] = 0x70;
    ucComMF522Buf [ 6 ] = 0;
	
    for ( uc = 0; uc < 4; uc ++ )
    {
    	ucComMF522Buf [ uc + 2 ] = * ( pSnr + uc );
    	ucComMF522Buf [ 6 ] ^= * ( pSnr + uc );
    }
		
    CalulateCRC ( ucComMF522Buf, 7, & ucComMF522Buf [ 7 ] );
  
    ClearBitMask ( Status2Reg, 0x08 );

    ucN = PcdComMF522 ( PCD_TRANSCEIVE, ucComMF522Buf, 9, ucComMF522Buf, & ulLen3 );
    
    if ( ( ucN == MI_OK ) && ( ulLen3 == 0x18 ) )
      ucN = MI_OK;  
    else
      ucN = MI_ERR;    

		
    return ucN;
		
		
}

//*********************************************************************************************************************************************	
// * 函数名：PcdAuthState      PcdAuthState ( 0x60, 0x01, MimaKEY, ucArray_ID1 )
// * 描述  ：验证卡片密码
// * 输入  ：ucAuth_mode，密码验证模式
// *                     = 0x60，验证A密钥
// *                     = 0x61，验证B密钥
// *         u8 ucAddr，块地址
// *         pKey，密码
// *         pSnr，卡片序列号，4字节
// * 返回  : 状态值
// *         = MI_OK，成功
// * 调用  ：外部调用
//*********************************************************************************************************************************************	
char PcdAuthState (unsigned char ucAuth_mode,unsigned char ucAddr,unsigned char * pKey,unsigned char * pSnr )
{
    char cStatus;
	  unsigned char uc;
//    unsigned long ulLen4;

    ucComMF522Buf [ 0 ] = ucAuth_mode;
    ucComMF522Buf [ 1 ] = ucAddr;
	
    for ( uc = 0; uc < 6; uc ++ )
	    ucComMF522Buf [ uc + 2 ] = * ( pKey + uc );   
	
    for ( uc = 0; uc < 6; uc ++ )
	    ucComMF522Buf [ uc + 8 ] = * ( pSnr + uc );   

    cStatus = PcdComMF522 ( PCD_AUTHENT, ucComMF522Buf, 12, ucComMF522Buf, & ulLen4 );
	
    if ( ( cStatus != MI_OK ) || ( ! ( ReadRawRC ( Status2Reg ) & 0x08 ) ) )
      cStatus = MI_ERR;   
    
		
    return cStatus;
		
		
}

//*********************************************************************************************************************************************	
// * 函数名：PcdWrite
// * 描述  ：写数据到M1卡一块
// * 输入  ：u8 ucAddr，块地址
// *         pData，写入的数据，16字节
// * 返回  : 状态值
// *         = MI_OK，成功
// * 调用  ：外部调用
//*********************************************************************************************************************************************	
char PcdWrite (unsigned char ucAddr,unsigned char * pData )
{
    char cStatus;
	  unsigned char uc;

//    unsigned long ulLen5;
     
    
    ucComMF522Buf [ 0 ] = PICC_WRITE;
    ucComMF522Buf [ 1 ] = ucAddr;
	
    CalulateCRC ( ucComMF522Buf, 2, & ucComMF522Buf [ 2 ] );
 
    cStatus = PcdComMF522 ( PCD_TRANSCEIVE, ucComMF522Buf, 4, ucComMF522Buf, & ulLen5 );

    if ( ( cStatus != MI_OK ) || ( ulLen5 != 4 ) || ( ( ucComMF522Buf [ 0 ] & 0x0F ) != 0x0A ) )
      cStatus = MI_ERR;   
        
    if ( cStatus == MI_OK )
    {
			//memcpy(ucComMF522Buf, pData, 16);
      for ( uc = 0; uc < 16; uc ++ )
			  ucComMF522Buf [ uc ] = * ( pData + uc );  
			
      CalulateCRC ( ucComMF522Buf, 16, & ucComMF522Buf [ 16 ] );

      cStatus = PcdComMF522 ( PCD_TRANSCEIVE, ucComMF522Buf, 18, ucComMF522Buf, & ulLen5 );
			
			if ( ( cStatus != MI_OK ) || ( ulLen5 != 4 ) || ( ( ucComMF522Buf [ 0 ] & 0x0F ) != 0x0A ) )
        cStatus = MI_ERR;   
			
    } 
		
		
    return cStatus;
		
		
}


//*********************************************************************************************************************************************	
// * 函数名：PcdRead
// * 描述  ：读取M1卡一块数据
// * 输入  ：u8 ucAddr，块地址
// *         pData，读出的数据，16字节
// * 返回  : 状态值
// *         = MI_OK，成功
// * 调用  ：外部调用
//*********************************************************************************************************************************************	
char PcdRead (unsigned char ucAddr,unsigned char * pData )
{
    char cStatus;
	  unsigned char uc; 
//    unsigned long ulLen6;
    

    ucComMF522Buf [ 0 ] = PICC_READ;
    ucComMF522Buf [ 1 ] = ucAddr;
	
    CalulateCRC ( ucComMF522Buf, 2, & ucComMF522Buf [ 2 ] );
   
    cStatus = PcdComMF522 ( PCD_TRANSCEIVE, ucComMF522Buf, 4, ucComMF522Buf, & ulLen6 );
	
    if ( ( cStatus == MI_OK ) && ( ulLen6 == 0x90 ) )
    {
			for ( uc = 0; uc < 16; uc ++ )
        * ( pData + uc ) = ucComMF522Buf [ uc ];   
    }
		
    else
      cStatus = MI_ERR;   
    
		
    return cStatus;
		
		
}



//*********************************************************************************************************************************************	
// * 函数名：PcdHalt
// * 描述  ：命令卡片进入休眠状态
// * 输入  ：无
// * 返回  : 状态值
// *         = MI_OK，成功
// * 调用  ：外部调用
//*********************************************************************************************************************************************	
char PcdHalt( void )
{

//	unsigned long  ulLen7;
  

  ucComMF522Buf [ 0 ] = PICC_HALT;
  ucComMF522Buf [ 1 ] = 0;
	
  CalulateCRC ( ucComMF522Buf, 2, & ucComMF522Buf [ 2 ] );
 	PcdComMF522 ( PCD_TRANSCEIVE, ucComMF522Buf, 4, ucComMF522Buf, & ulLen7 );

  return MI_OK;
	
}



//*********************************************************************************************************************************************	
//void IC_CMT (unsigned char * UID,unsigned char * KEY,unsigned char RW,unsigned char * Dat )
//{
////  unsigned char ucArray_ID [ 4 ] = { 0 };//先后存放IC卡的类型和UID(IC卡序列号)
//  
//	
//  PcdRequest ( 0x52, ucArray_ID );//寻卡

//  PcdAnticoll ( ucArray_ID );//防冲撞
//  
//  PcdSelect ( UID );//选定卡
//  
//  PcdAuthState ( 0x60, 0x10, KEY, UID );//校验
//	

//	if ( RW )//读写选择，1是读，0是写
//    PcdRead ( 0x10, Dat );
//   
//   else 
//     PcdWrite ( 0x10, Dat );
//   
//	 
//   PcdHalt ();
//	 
//	 
//}

//*********************************************************************************************************************************************	
//
//*********************************************************************************************************************************************	
void RFID_Initial(void)
{
	unsigned char i,CheckSum; 
	F_EE_RFID = 1;
	while(F_EE_RFID)
	{	
		EEPROM_Minutes = 0;
		EEPROM_Hours = 0;
		EEPROM_Days = 0;
		ucArray_ID[0] = 0xAA;
		ucArray_ID[1] = 0;
		ucArray_ID[2] = 0;
		ucArray_ID[3] = 0;
		ucArray_ID[4] = 'K';
		ucArray_ID[5] = '1';
		ucArray_ID[6] = '0';						
		ucArray_ID[7] = '0';
		ucArray_ID[8] = '0';													
		ucArray_ID[9] = 0x11;			//默认机型：2910A													
		for(i=10;i<15;i++)
		{
			ucArray_ID[i] = 0;
		}
		
		CheckSum = 0;
		for(i=0;i<15;i++)
		{
			CheckSum += ucArray_ID[i];

		}
		ucArray_ID[15] = CheckSum;

		PcdWrite ( 0x01, ucArray_ID );
		
		NOP(10);
		
		PcdRead  ( 0x01, ucArray_ID );
		
		if((ucArray_ID[0] == 0xAA)&&(ucArray_ID[1] == EEPROM_Minutes)&&(ucArray_ID[2] == EEPROM_Hours)&&(ucArray_ID[3] == EEPROM_Days)
			&&(ucArray_ID[4] == 'K')&&(ucArray_ID[5] = '1')&&(ucArray_ID[6] == '0')&&(ucArray_ID[7] == '0')&&(ucArray_ID[8] == '0')
			&&(ucArray_ID[15] == CheckSum))
		{
			F_EE_RFID = 0;
			
		}
	}
}


//*********************************************************************************************************************************************	
//
//*********************************************************************************************************************************************	
void IC_test ( void )
{

	unsigned char i,ucStatusReturn,CheckSum,Mashine_temp,temp;                                                                        //返回状态
																																																									//防止连续打卡标志量
//  F_RFID_Find = 1;
	
	if(F_POWERON)
	{
		Second5S_RFID++;
		if(Second5S_RFID>=5)
		{
			Second5S_RFID = 0;
			
			if(!F_RFID_Find)
			{

				WDTR = 0X5A;					//clear watch dog timer
				if ( ( ucStatusReturn = PcdRequest ( PICC_REQALL, ucArray_ID ) ) != MI_OK )                                    //寻卡
					ucStatusReturn = PcdRequest ( PICC_REQALL, ucArray_ID );		                                                 //若失败再次寻卡
				
				if ( ucStatusReturn != MI_OK )                                                                                 //防止连续打卡
				{
					F_RFID_Find = 0;
					Count5Time++;
		//			if(Count5Time==9)
		//			{
						PcdHalt ();
						PcdAntennaOff ();
		//			}
					if(Count5Time>=10)
					{
						Count5Time = 10;
						//连续5次都没有感应到卡，则清除相应的数据
						F_RFID_OK =0;
						ucArray_ID1[0] = 0;
						ucArray_ID1[1] = 0;
						ucArray_ID1[2] = 0;
						ucArray_ID1[3] = 0;
						
					}
					
				}
				else
				{
					PcdAntennaOn ();
					Delay1ms(1);
					Count5Time = 0;
				}
				
				if ( ( ucStatusReturn == MI_OK ) && ( F_RFID_Find == 0 ) )
				{
					if ( PcdAnticoll ( ucArray_ID ) == MI_OK )                                                                   //防冲撞（当有多张卡进入读写器操作范围时，防冲突机制会从其中选择一张进行操作）
					{
						
						ucArray_ID1[0] = ucArray_ID[0];
						ucArray_ID1[1] = ucArray_ID[1];	
						ucArray_ID1[2] = ucArray_ID[2];
						ucArray_ID1[3] = ucArray_ID[3];			

						
						if((ucStatusReturn = PcdSelect (ucArray_ID1 ))== MI_OK ) 	//选定卡
						{
		//其中   0x60，验证A密钥   0x10  为块地址    KEY，密码     UID为卡序列号4字节				
							if((ucStatusReturn = PcdAuthState ( 0x60, 0x01, MimaKEY, ucArray_ID1 ))== MI_OK)	//校验	
							{
		//RFID的扇区0块1数据规划：
		//0x00:	首次，数据为0xAA			0x01:	EEPROM_Minutes	 0x02:	EEPROM_Hours	0x03:	EEPROM_Days   0x04-8: K1000  0x09:0x11  2910A 
								PcdRead  ( 0x01, ucArray_ID );			
								if(ucArray_ID[0] == 0xAA )
								{
								
										if((ucArray_ID[4] == 'K')&&(ucArray_ID[5] == '1')&&(ucArray_ID[6] == '0')&&(ucArray_ID[7] == '0')&&(ucArray_ID[8] == '0'))
										{
											Mashine_temp = ucArray_ID[9];
											temp = (Mashine>>4);
											CheckSum = (Mashine & 0x0F);
											
											if((temp < 20)&&(temp==CheckSum))
											{ //机型正确
												
												CheckSum = 0;
												for(i=0;i<15;i++)
												{
													CheckSum += ucArray_ID[i];
													
												}

												if(CheckSum == ucArray_ID[15])
												{
													F_RFID_Find = 1; 
													
													F_RFID_OK =1;
													Mashine = Mashine_temp;
													

													if(!F_RFID_First)
													{ //上电 首次读取机器型号
															F_RFID_First = 1;
														
															EEPROM_Minutes = ucArray_ID[1];
															EEPROM_Hours = ucArray_ID[2];
															EEPROM_Days =  ucArray_ID[3];
														
															LifeHoursCal();
														
															if(F_LifeOver)
															{ //已经上报
																F_ShangBao_Life = 1;
															}
															else
															{ //没上报
																F_ShangBao_Life = 0;
															}	
														
													}
													else
													{ //不是上电后的首次，则是存储数据
														while(F_EE_RFID)
														{
															ucArray_ID[0] = 0xAA;
															ucArray_ID[1] = EEPROM_Minutes;
															ucArray_ID[2] = EEPROM_Hours;
															ucArray_ID[3] = EEPROM_Days;
															ucArray_ID[4] = 'K';
															ucArray_ID[5] = '1';
															ucArray_ID[6] = '0';						
															ucArray_ID[7] = '0';
															ucArray_ID[8] = '0';													
															ucArray_ID[9] = 0x11;			//默认机型：2913A													
															for(i=10;i<15;i++)
															{
																ucArray_ID[i] = 0;
															}
															
															CheckSum = 0;
															for(i=0;i<15;i++)
															{
																CheckSum += ucArray_ID[i];
														
															}
															ucArray_ID[15] = CheckSum;
											
															PcdWrite ( 0x01, ucArray_ID );
															
															NOP(10);
															
															PcdRead  ( 0x01, ucArray_ID );
															
															if((ucArray_ID[0] == 0xAA)&&(ucArray_ID[1] == EEPROM_Minutes)&&(ucArray_ID[2] == EEPROM_Hours)&&(ucArray_ID[3] == EEPROM_Days)
																&&(ucArray_ID[4] == 'K')&&(ucArray_ID[5] = '1')&&(ucArray_ID[6] == '0')&&(ucArray_ID[7] == '0')&&(ucArray_ID[8] == '0')
																&&(ucArray_ID[15] == CheckSum))
															{
																F_EE_RFID = 0;
																
															}

														}

													}
													
													if(MashineOld != Mashine)
													{ //不相等需要存储，且更新
														F_EEPROMLife = 1;
														MashineOld = Mashine;
													
													}
												}
												else
												{
													F_RFID_OK =0;
												}
													
												
											}
											
											else
											{
												F_RFID_OK =0;
											}
										}
										else
										{ //初期需要初始化，后期要屏蔽
												F_RFID_OK =0;
												RFID_Initial();
										}	
									}
									else
									{ //初期需要初始化，后期要屏蔽
										RFID_Initial();
									}
									
								}
								else
								{
									
									F_RFID_OK =0;
									
								}
								PcdHalt ();
								PcdAntennaOff ();
						}		
					}			
				}

			}			
		}
	}
		
}

#endif


