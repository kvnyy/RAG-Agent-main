#ifndef QUEN_H
#define QUEN_H
void INITQ(int *front,int *rear);
unsigned int EMPTYQ(int front,int rear);
int ADDQ(unsigned char *QUEUE,int front,int *rear,unsigned char item,unsigned int Queue_length_max) ;
unsigned int GETQ(unsigned char *QUEUE,int front,int rear,unsigned char *item,unsigned int i,unsigned int Queue_length_max);
int DELCQ(unsigned char *QUEUE,int *front,int rear,unsigned char *item,unsigned int Queue_length_max);
unsigned int QLEN(int front,int rear,unsigned int *length,unsigned int Queue_length_max);
#endif
