/*************************************************
Copyright: 
File name: api_quene.h
Author: 
Version: V00
Description:协议队列

Others:
Log:20200611 初版
*************************************************/
#ifndef API_QUEN_H
#define API_QUEN_H

#ifdef __cplusplus
extern "C" {
#endif

/*include--------------------------------------------------*/
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*define---------------------------------------------------*/
#define QUEN_BUFF_MAX_LEN  1024

#pragma pack(1)
typedef struct{
	uint16_t quen_Capacity;  
	uint16_t quen_Head;
	uint16_t quen_Tail;
	uint8_t *quen_Buff;
}QUEN_DATATYPE_T;

#pragma pack()
/*globle variable------------------------------------------*/
extern uint8_t quen_databuff[QUEN_BUFF_MAX_LEN];
extern QUEN_DATATYPE_T quen_data_info;
/*private variable-----------------------------------------*/

/*function declare-----------------------------------------*/
void INITQ(void);
unsigned char EMPTYQ(void);
int ADDQ(unsigned char item);
unsigned int GETQ(unsigned char *item,unsigned int short i);
int DELCQ(unsigned char *QUEUE,int *front,int rear,unsigned char *item,unsigned int Queue_length_max);
unsigned int QLEN(unsigned int short *length);

/*----------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

#endif
