#ifndef __BF7612CMXX_API_TK_H__
#define __BF7612CMXX_API_TK_H__

extern void BF7612CMXX_Set_Touch_Flag(void);

extern uchar Sns_Count;

#if SNS_NUM
extern void CTK_Set_Para(void);
extern unsigned int   code 	FTH[];
extern unsigned char  code 	SNS[];
extern unsigned int   code 	PUIV[]; 
extern unsigned char  xdata sensor_open[];
extern unsigned int   xdata pull_i_value[];
extern unsigned char  xdata touch_left_count[];
extern unsigned char  xdata over_p_noise_count[];
extern unsigned char  xdata under_p_noise_count[];
extern unsigned char  xdata over_n_noise_count[];
extern unsigned char  xdata under_n_noise_count[];
extern unsigned char  xdata n_base_line_reno_count[];
extern unsigned int   xdata n_base_line[];
extern unsigned char  xdata touch_confirm_count[];


#if UN_NORMAL_CHECK
extern unsigned char xdata un_normal_count;
extern unsigned char xdata un_normal_recover_count;
extern bit un_normal_flag;
extern unsigned long xdata adjust_flag;
extern void Rawdata_Un_Normal(uchar sns_num);
#endif

#endif



#endif  