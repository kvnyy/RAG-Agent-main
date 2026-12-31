#include  "..\USER_HALL\inc\quen.h"
unsigned int QLEN(int front,int rear,unsigned int *length,unsigned int Queue_length_max);
//初始化队列
void INITQ(int *front,int *rear)
{
	*front = 0;
	*rear  = 0;
}


//判断队列是否为空
unsigned int EMPTYQ(int front,int rear)
{
	return front == rear;
}

//取当前队头操作
unsigned int GETQ(unsigned char *QUEUE,int front,int rear,unsigned char *item,unsigned int i,unsigned int Queue_length_max)
{
	unsigned int j = 0;
	if(EMPTYQ(front,rear))//判断是否为空
	{
		return 0;
	}
	if(QLEN(front,rear,&j,Queue_length_max)<(i+1))//判断数据长度 如果符合索取的数据的长度 可以取出
	{
		return 0;
	}
	else
	{
		j = (front+1+i)% Queue_length_max;
		*item = *(QUEUE+j);
		return 1;
	}
}

//队列插入 进队
int ADDQ(unsigned char *QUEUE,int front,int *rear,unsigned char item,unsigned int Queue_length_max) 
{
	if(((*rear+1)% Queue_length_max)==front)//循环队列已满 返回0 
	{
		return 0;
	}
	else
	{
		*rear = (*rear+1)% Queue_length_max;
		QUEUE[*rear]=item;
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
unsigned int QLEN(int front,int rear,unsigned int *length,unsigned int Queue_length_max)
{
	*length = (Queue_length_max+rear-front) %  Queue_length_max;
	return *length;
}
