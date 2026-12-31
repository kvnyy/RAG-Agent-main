#ifndef API_IAP_COMMON_H
#define API_IAP_COMMON_H

#ifdef __cplusplus
extern "C" {
#endif

/*incldue---------------------------------------------------------------------*/
#include "api_ota_ymodem.h"

/*define----------------------------------------------------------------------*/

/*
	Boot        0x00000~0x01FFF   8KB    page 0~15
	APP1        0x02000~0x107FF   58KB   page 16~131
	隔离页       0x10800~0x109FF   512B   page 132
	OTA标志页   0x10A00~0x10BFF   512B   page 133
	隔离页      0x10C00~0x10DFF   512B   page 134
	APP2        0x10E00~0x1F5FF   58KB   page 135~250
	预留区      0x1F600~0x1FFFF   2.5KB  page 251~255	
*/

#define IAPUP_FLAG_VAL        	0x55332211 //
#define CMD_STRING_SIZE       	128
#define IAP_OTAUP_FLAG_ADDR   	0X10A00    //存储OTA升级标志位 原先0x10e00
#define ApplicationAddress    	0x10E00    //存储接收的代码
#define APP1_START_ADDR       	0x02000    //APP1开始地址
#define APP2_START_ADDR       	0x10E00    //APP2开始地址
#define REMAIN_FALSH_SPACE    	0x09E8     //剩余2.5KB, 原先是10K

//#define PAGE_SIZE             (0x800)  /* 2 Kbytes */
//#define FLASH_SIZE            (0xC800) /* 50 KBytes */
#define IAP_FLASH_SIZE          (0x1E000)  //120KB = 128KB - 8KB
#define BOOT_LOAD_ADDR          (0X00000000)

typedef  void (*pFunction)(void);

//计算app空间大小 58K
 #define FLASH_IMAGE_SIZE       0XE800 // 58* 1024)
// #define FLASH_IMAGE_SIZE      (uint32_t)(IAP_FLASH_SIZE - ApplicationAddress - REMAIN_FALSH_SPACE) // (uint32_t) (FLASH_SIZE - (ApplicationAddress - 0x08000000))


#define IS_AF(c)  ((c >= 'A') && (c <= 'F'))
#define IS_af(c)  ((c >= 'a') && (c <= 'f'))
#define IS_09(c)  ((c >= '0') && (c <= '9'))
#define ISVALIDHEX(c)  IS_AF(c) || IS_af(c) || IS_09(c)
#define ISVALIDDEC(c)  IS_09(c)
#define CONVERTDEC(c)  (c - '0')

#define CONVERTHEX_alpha(c)  (IS_AF(c) ? (c - 'A'+10) : (c - 'a'+10))
#define CONVERTHEX(c)   (IS_09(c) ? (c - '0') : CONVERTHEX_alpha(c))
#define SerialPutString(x) Serial_PutString((uint8_t*)(x))

/**/
#define REG32(addr)     (*(volatile uint32_t *)(uint32_t)(addr))
#define REG16(addr)     (*(volatile uint16_t *)(uint32_t)(addr))
#define REG8(addr)      (*(volatile uint8_t *)(uint32_t)(addr))
/**/
typedef struct{
	uint32_t flag_val;
	uint32_t binfile_len;
	uint32_t binfile_chksum;
}IAPUP_INFO_T;

/**/
extern IAPUP_INFO_T g_otaflag_info;

extern uint8_t g_ymoderx_keydata ;
extern _Bool g_ymodrx_f;
extern uint32_t s_binfile_len;
extern uint32_t s_binfile_checksum;

void Int2Str(uint8_t* str,int32_t intnum);
uint32_t Str2Int(uint8_t *inputstr,int32_t *intnum);
uint32_t GetIntegerInput(int32_t * num);
uint32_t SerialKeyPressed(uint8_t *key);
uint8_t GetKey(void);
void SerialPutChar(uint8_t c);
void Serial_PutString(uint8_t *s);
void GetInputString(uint8_t * buffP);
uint32_t FLASH_PagesMask(__IO uint32_t Size);
void FLASH_DisableWriteProtectionPages(void);
void flash_erase_usr_fun(uint32_t start_addr,uint32_t end_addr);
//void flash_writer_usr_fun(uint16_t data_len,uint8_t *data,uint32_t start_addr);
void flash_writer_usr_word_fun(uint16_t data_len,uint8_t *data,uint32_t start_addr);
uint8_t all_bindata_chk(void);
//HAL_StatusTypeDef flash_halfword_writer(uint32_t addr,uint16_t data);
HAL_StatusTypeDef flash_word_writer(uint32_t addr,uint32_t data);
uint8_t otaup_flag_save_fun(void);
void Main_Menu(void);
void SerialDownload(void);
void SerialUpload(void);
uint8_t Execute_user_Program(void);
/*-------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

#endif  /* _COMMON_H */
