#ifndef __API_IIC_24C02_H__
#define __API_IIC_24C02_H__


#define IIC_24C02 			0//24C02读写，1:使能编译，0:不使能编译，此功能在有EEPROM功能芯片上有效

#if IIC_24C02 

	#define SET_SDA()   DATAA |= 0x04
	#define CLR_SDA()   DATAA &= ~0x04
	#define OUT_SDA()   ODRAIN_EN &= ~0x04;PU_PA |= 0x04;TRISA &= ~0x04
	#define IN_SDA()    ODRAIN_EN &= ~0x04;PU_PA |= 0x04;TRISA |= 0x04
	#define SDA()       DATAA & 0x04

	#define SET_SCL()   DATAA |= 0x08
	#define CLR_SCL()   DATAA &= ~0x08
	#define OUT_SCL()   ODRAIN_EN &= ~0x08;PU_PA |= 0x08;TRISA &= ~0x08
	#define IN_SCL()    ODRAIN_EN &= ~0x08;PU_PA |= 0x08;TRISA |= 0x08



	#define NACK    1
	#define ACK     0

	extern void  IC24C02_Init();
	extern void  DelayMilliSeconds(uint _milliSec);
	extern void  Delay(uchar time);
	extern void  Start();
	extern void  Stop();
	extern void  Respond(uchar ACKSignal);
	extern uchar ReceiveByte();
	extern bit   SendByteAndGetNACK(uchar dataToSend);

	extern void IICM_WriteDeviceFromData_24C02(uchar deviceAddr, uchar *dataSource, uchar lengthOfData,uchar FormNByte);
	extern void IICM_ReadDeviceDataTo_24C02(uchar deviceAddr, uchar *target, uchar lengthOfData,uchar FormNByte);

	extern void IICM_CurrentAddressRead_24C02(uchar deviceAddr,uchar *target, uchar lengthOfData);
	extern void IICM_RandomRead_24C02(uchar deviceAddr, uchar wordAddr,uchar *target, uchar lengthOfData);
	extern void IICM_SequentialRead_24C02(uchar deviceAddr, uchar wordAddr,uchar *target, uchar lengthOfData);

	extern void IICM_ByteWrite_24C02(uchar deviceAddr,uchar wordAddr, uchar *dataSource, uchar lengthOfData);
	extern void IICM_PageWrite_24C02(uchar deviceAddr,uchar wordAddr, uchar *dataSource, uchar lengthOfData);
#endif

#endif