//*********************************************************************************************************************************************	
// File   :  .h
// Author :  Chen Jia Sheng
//        :  Xiamen Chipsun
//*********************************************************************************************************************************************	
#ifndef _SPI_h_
#define _SPI_h_
//*********************************************************************************************************************************************	
#if RFID_EN	
//*********************************************************************************************************************************************	
#define	IO_RFID_Reset						P62
#define RFID_ResetMON()					SETB1(P6M,2);							//0输入  1输出
#define RFID_ResetUR()					SETB0(P6UR,2);						//1上拉  0禁止
#define RFID_ResetDisable()			IO_RFID_Reset = 1	
#define RFID_ResetEnable()			IO_RFID_Reset = 0	

#define	IO_RFID_CS							P61
#define RFID_CSMON()						SETB1(P6M,1);							//0输入  1输出
#define RFID_CSUR()							SETB0(P6UR,1);						//1上拉  0禁止
#define RFID_CSDisable()				IO_RFID_CS = 1	
#define RFID_CSEnable()					IO_RFID_CS = 0	


#define	IO_SPI_CLK							P24
#define SPI_CLKMON()						SETB1(P2M,4);							//0输入  1输出
#define SPI_CLKUR()							SETB0(P2UR,4);						//1上拉  0禁止
#define SPI_CLK_HI()						IO_SPI_CLK = 1
#define SPI_CLK_LOW()						IO_SPI_CLK = 0

//（1）MOSI – 主器件数据输出，从器件数据输入
//（2）MISO – 主器件数据输入，从器件数据输出
#define	IO_MOSI								P22
#define MOSIMON()							SETB1(P2M,2);							//0输入  1输出
#define MOSIUR()							SETB1(P2UR,2);						//1上拉  0禁止
#define MOSI_HI()							IO_MOSI = 1
#define MOSI_LOW()						IO_MOSI = 0

#define	IO_MISO								P21
#define MISOMON()							SETB0(P2M,1);							//0输入  1输出
#define MISOUR()							SETB1(P2UR,1);						//1上拉  0禁止
#define MISO_HI()							IO_MISO = 1

//*********************************************************************************************************************************************	
void  Initial_SPI(void);
void SPI_SendByte (unsigned char byte);
unsigned char SPI_ReadByte (void);

#endif

#endif