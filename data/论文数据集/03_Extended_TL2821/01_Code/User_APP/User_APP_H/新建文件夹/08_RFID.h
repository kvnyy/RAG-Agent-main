//*********************************************************************************************************************************************	
// File   :  .h
// Author :  Chen Jia Sheng
//        :  Xiamen Chipsun
//*********************************************************************************************************************************************	
#ifndef _RFID_h_
#define _RFID_h_	
//*********************************************************************************************************************************************	
#if RFID_EN	
//*********************************************************************************************************************************************	
//MF522命令字
//*********************************************************************************************************************************************	
#define PCD_IDLE              0x00               //取消当前命令
#define PCD_AUTHENT           0x0E               //验证密钥
#define PCD_RECEIVE           0x08               //接收数据
#define PCD_TRANSMIT          0x04               //发送数据
#define PCD_TRANSCEIVE        0x0C               //发送并接收数据
#define PCD_RESETPHASE        0x0F               //复位
#define PCD_CALCCRC           0x03               //CRC计算

//*********************************************************************************************************************************************	
//Mifare_One卡片命令字
//*********************************************************************************************************************************************	
#define PICC_REQIDL           0x26               //寻天线区内未进入休眠状态
#define PICC_REQALL           0x52               //寻天线区内全部卡
#define PICC_ANTICOLL1        0x93               //防冲撞
#define PICC_ANTICOLL2        0x95               //防冲撞
#define PICC_AUTHENT1A        0x60               //验证A密钥
#define PICC_AUTHENT1B        0x61               //验证B密钥
#define PICC_READ             0x30               //读块
#define PICC_WRITE            0xA0               //写块
#define PICC_DECREMENT        0xC0               //扣款
#define PICC_INCREMENT        0xC1               //充值
#define PICC_RESTORE          0xC2               //调块数据到缓冲区
#define PICC_TRANSFER         0xB0               //保存缓冲区中数据
#define PICC_HALT             0x50               //休眠

//*********************************************************************************************************************************************	
//MF522 FIFO长度定义
//*********************************************************************************************************************************************	
#define DEF_FIFO_LENGTH       64                 //FIFO size=64byte
#define MAXRLEN  18

//*********************************************************************************************************************************************	
//MF522寄存器定义
//*********************************************************************************************************************************************	
// PAGE 0
#define     RFU00                 0x00    		//预留
#define     CommandReg            0x01    		//启动或取消命令字    
#define     ComIEnReg             0x02    		//中断请求使能位    
#define     DivlEnReg             0x03    		//中断请求使能位      
#define     ComIrqReg             0x04      	//包含中断请求位  
#define     DivIrqReg             0x05      	//包含中断请求位
#define     ErrorReg              0x06      	//最后的执行命令的错误状态错误位    
#define     Status1Reg            0x07      	//包含通信的状态位    
#define     Status2Reg            0x08      	//包含接收和发送的状态位    
#define     FIFODataReg           0x09      	//输入和输出的64位FIFO寄存器
#define     FIFOLevelReg          0x0A      	//显示FIFO的存储的字节数
#define     WaterLevelReg         0x0B      	//定义FIFO数据溢出的警告级别
#define     ControlReg            0x0C      	//包含杂项控制寄存器
#define     BitFramingReg         0x0D      	//位面向幁的调整
#define     CollReg               0x0E      	//在RF界面上检测到的第一个位碰撞的位的位置
#define     RFU0F                 0x0F      	//预留
// PAGE 1     
#define     RFU10                 0x10      	//预留
#define     ModeReg               0x11      	//定义发送和接收的一般模式
#define     TxModeReg             0x12      	//定义发送的波特率和帧
#define     RxModeReg             0x13      	//定义接收的波特率和帧
#define     TxControlReg          0x14      	//控制驱动天线的TX1和TX2的控制逻辑寄存器
#define     TxAutoReg             0x15      	//控制TX调整的设置
#define     TxSelReg              0x16      	//选择驱动天线的内部时钟源
#define     RxSelReg              0x17      	//选择内部接收器的设置
#define     RxThresholdReg        0x18      	//选择位解码器的门槛值
#define     DemodReg              0x19      	//定义解调器的设置
#define     RFU1A                 0x1A      	//预留
#define     RFU1B                 0x1B      	//预留
#define     MifareReg             0x1C      	//控制一些MIFARE的通信发送参数
#define     RFU1D                 0x1D      	//控制一些MIFARE的通信接收参数
#define     RFU1E                 0x1E      	//预留
#define     SerialSpeedReg        0x1F      	//选择UART的波特率
// PAGE 2    
#define     RFU20                 0x20      	//预留
#define     CRCResultRegM         0x21      	//显示CRC计算结果的MSB
#define     CRCResultRegL         0x22      	//显示CRC计算结果的LSB
#define     RFU23                 0x23      	//预留
#define     ModWidthReg           0x24      	//控制ModWidth的设置
#define     RFU25                 0x25      	//预留
#define     RFCfgReg              0x26      	//配置接收器的增益
#define     GsNReg                0x27      	//选择天线驱动器TX1和TX2的电导进行调制
#define     CWGsCfgReg            0x28      	//
#define     ModGsCfgReg           0x29      	//
#define     TModeReg              0x2A      	//定义内部定时器的设置
#define     TPrescalerReg         0x2B      	//定义内部定时器的设置
#define     TReloadRegH           0x2C      	//定时器重载值
#define     TReloadRegL           0x2D      	//定时器重载值
#define     TCounterValueRegH     0x2E      	//定时器计时的当前值
#define     TCounterValueRegL     0x2F      	//定时器计时的当前值
// PAGE 3      
#define     RFU30                 0x30      	//预留
#define     TestSel1Reg           0x31      	//一般的测试信号配置
#define     TestSel2Reg           0x32      	//一般的测试信号配置和PRBS控制
#define     TestPinEnReg          0x33      	//使能D1-D7的输出驱动脚
#define     TestPinValueReg       0x34      	//档D1-D7作为IO口时，定义它们的值
#define     TestBusReg            0x35      	//显示内部测试总线的状态
#define     AutoTestReg           0x36      	//控制数字自动测试
#define     VersionReg            0x37      	//显示版本
#define     AnalogTestReg         0x38      	//控制AUX1和AUX2口
#define     TestDAC1Reg           0x39      	//定义TestDAC1的测试值  
#define     TestDAC2Reg           0x3A      	//定义TestDAC2的测试值    
#define     TestADCReg            0x3B      	//显示ADC I和Q的值   
#define     RFU3C                 0x3C      	//预留   
#define     RFU3D                 0x3D      	//预留   
#define     RFU3E                 0x3E      	//预留   
#define     RFU3F		  		        0x3F      	//预留

//*********************************************************************************************************************************************	
//和MF522通讯时返回的错误代码
//*********************************************************************************************************************************************	
#define 	MI_OK                 0x26      		//
#define 	MI_NOTAGERR           0xcc      		//
#define 	MI_ERR                0xbb      		//
	
 
//*********************************************************************************************************************************************	


//*********************************************************************************************************************************************	
extern bit F_RFID_Find ;  
extern bit F_RFID_Life;
extern bit F_RFID_First;
extern bit F_RFID_OK ;
extern bit F_ShangBao_Life;		//<=5%上报

//*********************************************************************************************************************************************	
void PcdReset ( void );
void M500PcdConfigISOType (unsigned char ucType );
char PcdRequest (unsigned char ucReq_code,unsigned char * pTagType );
char PcdAnticoll (unsigned char * pSnr );
char PcdSelect (unsigned char  * pSnr );
char PcdAuthState (unsigned char ucAuth_mode,unsigned char ucAddr,unsigned char * pKey,unsigned char * pSnr );
char PcdWrite (unsigned char ucAddr,unsigned char * pData );
char PcdRead (unsigned char ucAddr,unsigned char * pData );
char PcdHalt( void );
void IC_test ( void );
void PcdAntennaOff ( void );

#endif

#endif