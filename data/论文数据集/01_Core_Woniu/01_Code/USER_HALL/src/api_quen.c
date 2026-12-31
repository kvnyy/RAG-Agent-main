/*************************************************
Copyright: chipsun 2020
File name: api_quen.c
Author: 
Version: V00
Description:

Others:
Log:20200611 初版
*************************************************/
/*include--------------------------------------------------*/
#include  "api_quen.h"

/*define---------------------------------------------------*/

/*globle variable------------------------------------------*/
uint8_t quen_databuff[QUEN_BUFF_MAX_LEN] = {0x00};
QUEN_DATATYPE_T quen_data_info;
/*private variable-----------------------------------------*/

/*function declare-----------------------------------------*/
unsigned int QLEN(unsigned int short *length);
//初始化队列
void INITQ(void)
{
	quen_data_info.quen_Capacity = QUEN_BUFF_MAX_LEN;
	quen_data_info.quen_Head = 0;
	quen_data_info.quen_Tail = 0;
	quen_data_info.quen_Buff = quen_databuff;
}


//判断队列是否为空
unsigned char EMPTYQ(void)
{
	return quen_data_info.quen_Head == quen_data_info.quen_Tail;
}

//取当前队头操作
unsigned int GETQ(unsigned char *item,unsigned int short i)
{
	unsigned int short j = 0;
	if(EMPTYQ())//判断是否为空
	{
		return 0;
	}
	if(QLEN(&j)<(i+1))//判断数据长度 如果符合索取的数据的长度 可以取出
	{
		return 0;
	}
	else
	{
		j = (quen_data_info.quen_Head+1+i)% QUEN_BUFF_MAX_LEN;
		*item = quen_data_info.quen_Buff[j]; //*(QUEUE+j);
		return 1;
	}
}

//队列插入 进队
int ADDQ(unsigned char item) 
{
	if(((quen_data_info.quen_Tail+1) % QUEN_BUFF_MAX_LEN) == quen_data_info.quen_Head)//循环队列已满 返回0 
	{
		return 0;
	}
	else
	{
		quen_data_info.quen_Tail = (quen_data_info.quen_Tail + 1)% QUEN_BUFF_MAX_LEN;
		quen_data_info.quen_Buff[quen_data_info.quen_Tail] = item;
		return 1;
	}
}

//队列删除 出队
int DELCQ(unsigned char *QUEUE,int *front,int rear,unsigned char *item,unsigned int Queue_length_max)
{
	if(*front == rear)//队列为空，删除失败
	{
		return 0;
	}
	else
	{		
		*front = (*front+1)% Queue_length_max;
		*item = QUEUE[*front];
		return 1;
	}
}

//判断数据长度
unsigned int QLEN(unsigned int short *length)
{
	*length = (QUEN_BUFF_MAX_LEN+quen_data_info.quen_Tail-quen_data_info.quen_Head) %  QUEN_BUFF_MAX_LEN;
	return *length;
}
