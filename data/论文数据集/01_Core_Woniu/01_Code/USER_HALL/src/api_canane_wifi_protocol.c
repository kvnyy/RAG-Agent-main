/*************************************************
Copyright: chipsun 2020
File name: api_canane_wifi_protocol.c
Author:
Version: V00
Description:与

Others:
Log:20200611 初版
*************************************************/

/*include------------------------------------------------------*/
#include "api_canane_wifi_protocol.h"
// #include "api_wifi_adapter.h"
#include "app_filter_deal.h"
#include "app_tds_cal.h"
#include "datatype.h"
#include "app_wifi_app.h"
#include "app_work_statues.h"

/*define------------------------------------------------------*/
const char c_mcu_softver_string[5] = "1.0.4";
const char c_pcb_hardver_strung[5] = "1.0.0";
const char c_mcu_pk_str[] = "k075vHfS2nC";

/*globle variable---------------------------------------------*/
uint8_t g_pack_rxindex_arry[MCU_ACKINDEX_ARRY_LEN] = {0x00};
WF_NORMALFRAM_HEAD_T g_pack_rxhead_arry[MCU_ACKINDEX_ARRY_LEN] = {NULL};
uint8_t g_pack_txindex_arry[WF_CMD_TYPE_TESTSERVTOMCU] = {0x00};
uint16_t g_headre_buf[QUEN_DATABUF_NUM] = {0x00};		  // 存储接收的首位置
uint16_t g_tailre_buf[QUEN_DATABUF_NUM] = {0x00};		  // 存储接收的结束位置
uint8_t g_wifi_txdata_buf[WIFI_TX_DATA_LEN];			  //
uint8_t g_wifi_rxdata_buf[WIFI_RX_DATA_LEN];			  //
uint8_t g_wifi_rxdecode_buf[WIFI_RX_DECODE_LEN] = {0x00}; //
uint8_t g_wifi_txdecode_buf[WIFI_TX_DECODE_LEN] = {0x00}; //
uint8_t g_quen_databuf_cnt = 0;							  //
uint8_t g_quen_dealdata_cnt = 0;						  //
uint16_t g_wifi_txdecode_len = 0;						  //
uint16_t g_wifi_rxdecode_len = 0;						  //
WIFI_COMM_INFO_T g_wifi_com_info;						  //
WIFI_USER_FLAG_T g_wifi_usr_falg = {0x00};				  //
WIFI_USER_FLAG_EXE_T g_wifi_usr_extfalg = {0x00};
/**/
uint16_t g_wifi_cnnfail_t = 0; // 联网失败时间计时
/*协议变量*/
WIFI_NORMAL_FRAME_T g_normalfram_info;									//
WIFI_ACKFRAME_T g_ackfram_info;											//
WF_TwoByte_Type g_wfmode_cnnsta = {0x0000};								//
WIFI_REST_STA_T g_wifi_resetcmd = {0x00};								//
WF_DATETIME_T g_wf_nettime_info = {0x18, 0x0c, 0x12, 0x09, 0x10, 0x10}; //
// uint8_t g_wifi_clrcmd = 0;       //
uint8_t g_wifi_clrsta = 0;									 //
uint8_t g_wifi_flgoods_warn = 0;							 //
uint8_t g_wifi_autodisled = WF_AUTOLED_OPEN;				 //
uint8_t g_wifi_pk1setparam_val = CUSERVE_01PACKT_GETNETTIME; // 数据包1设置参数的命令值
uint8_t g_2gimsi_length = 0;								 //
uint8_t g_2gimei[WF_2GMIEI_LEN] = {0X00};
uint8_t g_2gimsi[WF_2GIMSI_LEN] = {0x00};
uint8_t g_unimac[WF_UNIMAC_LEN] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
uint8_t g_wf_errcode[WF_ERRCODE_LEN] = {0x00};
WF_2GBS_MSG_T g_2gmsg = {0X00};
uint8_t WF_2G_RSSI = 0;
uint8_t WF_2G_otacmd = 0;
uint8_t WF_modehardver[WF_MODEHARDVER_LEN] = {0x00};
uint8_t WF_modesofver[WF_MODESOFTVER_LEN] = {0x00};
uint8_t WF_modeiccid[WF_NODEICCID_LEN] = {0x00};
/*OTA*/
YMD_OTA_MSG_T g_otaup_msg = {0x00}; //

/*发送*/
WF_ACKCMDL_T g_wf_ackcmd_L = {0x00};
WF_MCUUPDATAL_T g_wf_dataup_L = {0x00};

#if 0
/*private variable--------------------------------------------*/
static uint8_t s_4Gmodeinfo_cnt = 0;			 // 计算4g模块硬件信息是否全部接收到
static uint16_t s_wifi_disconnect_cnt = 0;		 //
static uint16_t s_rxprocess_len = 0;			 //
static uint16_t s_u16buf_1 = 0, s_u16buf_2 = 0;	 //
static uint8_t s_u8buf_1 = 0;					 //
static WF_TwoByte_Type s_comdel_u16buf = {0x00}; //
// static WF_NORMALFRAM_HEAD_T *s_wfnormal_head = NULL; //
// static WF_ACKFRAM_HEAD_T *s_wfack_head = NULL; //
static uint8_t s_McuTxCmd_buf = WF_TXPERIODUP; // MCU发送的指令缓存
static uint8_t s_McuTxCmd_pre = WF_TXPERIODUP; // MCU之前发送的指令缓存
static uint8_t s_ResendT_cnt = 0;			   // 重发计时
static uint8_t s_TxIntev_cnt = 0;			   // 接收数据之后间隔多久重新发送
static uint8_t s_Resend_numbers = 0;		   // 重发次数
/**/
static uint8_t s_wfsend_1scnt = 0; // 10ms的时基
static uint16_t s_wf_senddata_preio_cnt = 0;
static uint16_t s_wf_lose_time_cnt = 0; // 模块断开时间
static uint16_t s_wf_aqnettime_cnt = 0; // 查询网络时间
/**/
static WF_TwoByte_Type s_txcomdel_u16buf_1 = {0x0000};
static WF_FourByte_Type s_txcomdel_u32buf_1 = {0x00000000};
static uint32_t s_savebottle_cal = 0;
#endif

/*function declare--------------------------------------------*/
/*extern Function---------------------------------------------*/

/*local function----------------------------------------------*/
uint8_t wifi_chcksum_cal(uint8_t *databuf, uint16_t len);
uint16_t rxdecode_deal_fun(uint8_t *d_dest_buf, uint8_t *d_src_buf, uint16_t *d_lenth);
uint16_t txdecode_deal_fun(uint8_t *d_dest_buf, uint8_t *d_src_buf, uint16_t *d_lenth);
uint8_t string_cmp_fun(uint8_t *src, uint8_t *dest, uint8_t len);
/*发送的数据*/
void canan_productkey_up(WF_NORMALFRAM_HEAD_T *d_framhead);
void canan_mcusfver_up(WF_NORMALFRAM_HEAD_T *d_framhead);
void canan_mcuhdver_up(WF_NORMALFRAM_HEAD_T *d_framhead);
void canan_chkmodmsg(void);
void canan_wificfg(uint8_t wifi_cfg_type);
void canan_mcuserv_01packt_up(uint8_t setparam_cmd);
void canan_mcuserv_02packt_up(void);
void canan_mcuserv_04packt_up(void);
void canan_mcuserv_05packt_up(void);
void canan_mcuserv_06packt_up(void);
void canan_mcuserv_err_up(void);
void canan_mcumod_ack(uint8_t ack_index);
void canan_mcuserve_ack(uint8_t ack_index);
// void canan_wificfg(uint8_t mode);
void canan_TLVdata_add(WF_DATA_PACK_T *buf, uint16_t inter_off);
void canan_senddata_en(void);
/*测试*/
#if (WIFIRCV_DATATEST_EN)
void canan_sendnettime_test(void);
#endif

#if 0
/*function----------------------------------------------------*/
/**
 * Function       : wifi_send_handle 10ms
 * Description    :
 * Arguments      : none
 * Return         : none
 */
void wifi_sendcycle_deal(void)
{
	if (g_wifi_usr_falg.bits.b_wfcnn_ok)
	{ // 连上云端 连上服务器
		if (g_wifi_usr_falg.bits.b_2G_info_getok)	// [IEMI] [IMSI] [硬件版本] [软件版本]
		{ // 已经接收到模块的硬件信息 收到4g模块设备信息 如IMIE
			if (!g_wifi_usr_falg.bits.b_02pk_up_en)
			{ // 第一次发送
				g_wf_dataup_L.bits.b_mcup2data_up = 1;	// 只在这里调用
				g_wifi_usr_falg.bits.b_02pk_up_en = 1;
				g_wf_dataup_L.bits.b_mcup4data_up = 1;
				g_wf_dataup_L.bits.b_mcup5data_up = 1;
				g_wf_dataup_L.bits.b_mcup6data_up = 1;
				g_wifi_usr_extfalg.bits.b_06pk_autodisleden = 1; // 自动息屏
				g_wifi_usr_falg.bits.b_06pk_handclren = 1;		 // 手动冲洗
				g_wifi_usr_falg.bits.b_06pk_flgoodswarn = 1;	 // 串货报警
			}
		}
		/**/
	}
	else
	{
		g_wifi_usr_falg.bits.b_2G_info_getok = 0;
	}
	s_wfsend_1scnt++;
	if (s_wfsend_1scnt >= WIFI_1SBASE_TIME)
	{ // 一秒调用
		s_wfsend_1scnt = 0;
		//		wifi_disconnect_delay();
		if (s_McuTxCmd_buf == WF_TXPERIODUP)
		{
			s_wf_senddata_preio_cnt++;
			if (s_wf_senddata_preio_cnt >= WIFI_DATA_SEND_CYCLE_TIME)
			{ // 5min
				s_wf_senddata_preio_cnt = 0;
				if (g_wifi_usr_falg.bits.b_wfcnn_ok)
				{										   // 连上云端
					g_wf_dataup_L.bits.b_mcup4data_up = 1; // 上报机器数据
					g_wf_dataup_L.bits.b_mcup6data_up = 1;
					g_wifi_usr_extfalg.bits.b_06pk_autodisleden = 1;
					g_wifi_usr_falg.bits.b_06pk_handclren = 1;
					g_wifi_usr_falg.bits.b_06pk_flgoodswarn = 1;
				}
			}
			else
			{ // 30S心跳包
				if ((s_wf_senddata_preio_cnt % WIFI_HEART_PK_TIME) == 1)
				{ //
					g_wf_dataup_L.bits.b_mcuchkmodmsg_up = 1;
				}
			}
			/*查询网络时间*/
			if (g_wifi_usr_falg.bits.b_wfcnn_ok)
			{
				s_wf_aqnettime_cnt++;
				if (s_wf_aqnettime_cnt >= WIFI_DATA_AQNETTIME_TIME) //30min
				//				if (s_wf_aqnettime_cnt >= 60)
				{
					s_wf_aqnettime_cnt = 0;
					// 发送获取网络时间
					g_wf_dataup_L.bits.b_mcup1data_up = 1;
					// 设置命令值
					g_wifi_pk1setparam_val = CUSERVE_01PACKT_GETNETTIME;
				}
			}
		}
		/*5min断网判断*/
		s_wf_lose_time_cnt++;
		if (s_wf_lose_time_cnt >= WIFI_LOST_TIME)
		{
			s_wf_lose_time_cnt = WIFI_LOST_TIME;
			/*串货报警*/
			//			g_wifi_flgoods_warn = 1;
			g_allother_usr_flag.bits.g_f_wifi_lostline = 1; // 断网标记
			g_wifi_usr_falg.bits.b_wfcnn_ok = 0;			// 标记为断网
		}
		/*5min信号弱判断*/
		if (g_wifi_usr_falg.bits.b_wfcnn_ok)
		{ // 联网成功
			g_wifi_cnnfail_t = 0;
		}
		else
		{		
			g_wifi_cnnfail_t++;
			if (g_wifi_cnnfail_t >= WIFI_CNNFAIL_TIME) 
			{// 断网 5min
				g_wifi_cnnfail_t = WIFI_CNNFAIL_TIME;
				g_allother_usr_flag.bits.g_f_wifinocnn_work = 1; // 联网失败标志
			}
		}
	}
}

/**
 * Function       : wifi_send_handle
 * Description    :
 * Arguments      : none
 * Return         : none
 */
void wifi_send_handle(void)
{
	if (s_McuTxCmd_buf == WF_TXPERIODUP)
	{
		s_TxIntev_cnt = 0;		 // 接收数据 间隔时间
		s_ResendT_cnt = 0;		 // 重新发送时间计时
		s_Resend_numbers = 0;	 // 发送次数
		if (g_wf_ackcmd_L.bytes) // wifi应答指令
		{
			if (g_wf_ackcmd_L.bits.b_mcumod_ack)
			{
				g_wf_ackcmd_L.bits.b_mcumod_ack = 0;
				s_McuTxCmd_buf = WF_MCUMOD_ACK;
			}
			else if (g_wf_ackcmd_L.bits.b_mcuserv_ack)
			{
				g_wf_ackcmd_L.bits.b_mcuserv_ack = 0;
				s_McuTxCmd_buf = WF_MCUSERV_ACK;
			}
			else if (g_wf_ackcmd_L.bits.b_mcupk_ack)
			{
				g_wf_ackcmd_L.bits.b_mcupk_ack = 0;
				s_McuTxCmd_buf = WF_MCUPK_ACK;
			}
			else if (g_wf_ackcmd_L.bits.b_mcusfver_ack)
			{
				g_wf_ackcmd_L.bits.b_mcusfver_ack = 0;
				s_McuTxCmd_buf = WF_MCUSFVER_ACK;
			}
			else if (g_wf_ackcmd_L.bits.b_mcuhdver_ack)
			{
				g_wf_ackcmd_L.bits.b_mcuhdver_ack = 0;
				s_McuTxCmd_buf = WF_MCUHDVER_ACK;
			}
			else if (g_wf_ackcmd_L.bits.b_mcurcv_test)
			{
				g_wf_ackcmd_L.bits.b_mcurcv_test = 0;
#if (WIFIRCV_DATATEST_EN)
				s_McuTxCmd_buf = WF_MCUPDATA_TEST;
#endif
			}
			else if (g_wf_ackcmd_L.bits.b_mcuwifcfg_ask)
			{
				g_wf_ackcmd_L.bits.b_mcuwifcfg_ask = 0;
				s_McuTxCmd_buf = WF_MCUWIFICFG_ASK;
			}
		}
		else if (g_wf_dataup_L.bytes) // 上报数据
		{
			// 每次循环只上报一次数据
			if (g_wf_dataup_L.bits.b_mcuerrcode_up)
			{ // 上报故障代码
				g_wf_dataup_L.bits.b_mcuerrcode_up = 0;
				s_McuTxCmd_buf = WF_MCUERRCODE_UP;
			}
			else if (g_wf_dataup_L.bits.b_mcup1data_up)
			{
				g_wf_dataup_L.bits.b_mcup1data_up = 0;
				s_McuTxCmd_buf = WF_MCUP1DATA_UP;
			}
			else if (g_wf_dataup_L.bits.b_mcup2data_up)
			{
				g_wf_dataup_L.bits.b_mcup2data_up = 0;
				s_McuTxCmd_buf = WF_MCUP2DATA_UP;
			}
			else if (g_wf_dataup_L.bits.b_mcup4data_up)
			{
				g_wf_dataup_L.bits.b_mcup4data_up = 0;
				s_McuTxCmd_buf = WF_MCUP4DATA_UP;
			}
			else if (g_wf_dataup_L.bits.b_mcup5data_up)
			{
				g_wf_dataup_L.bits.b_mcup5data_up = 0;
				s_McuTxCmd_buf = WF_MCUP5DATA_UP;
			}
			else if (g_wf_dataup_L.bits.b_mcup6data_up)
			{
				g_wf_dataup_L.bits.b_mcup6data_up = 0;
				s_McuTxCmd_buf = WF_MCUP6DATA_UP;
			}
			else if (g_wf_dataup_L.bits.b_mcup7data_up)
			{
				g_wf_dataup_L.bits.b_mcup7data_up = 0;
				s_McuTxCmd_buf = WF_MCUP7DATA_UP;
			}
			else if (g_wf_dataup_L.bits.b_mcuchkmodmsg_up)
			{
				g_wf_dataup_L.bits.b_mcuchkmodmsg_up = 0;
				s_McuTxCmd_buf = WF_MCUCHKMODMSG_UP;
			}
		}
	}
	/*发送数据*/
	if (s_McuTxCmd_buf > WF_TXPERIODUP)
	{
		switch (s_McuTxCmd_buf)
		{
		
		case WF_MCUMOD_ACK:
			canan_mcumod_ack(g_pack_rxindex_arry[MCU_MODDATAACK_INDEX]);
			s_McuTxCmd_pre = s_McuTxCmd_buf;
			s_McuTxCmd_buf = WF_TXINVAL;
			break;
		case WF_MCUSERV_ACK:
			canan_mcuserve_ack(g_pack_rxindex_arry[MCU_SERVATAACK_INDEX]);
			s_McuTxCmd_pre = s_McuTxCmd_buf;
			s_McuTxCmd_buf = WF_TXINVAL;
			break;
		case WF_MCUPK_ACK:
			canan_productkey_up(&g_pack_rxhead_arry[MCU_PKACK_INDEX]);
			s_McuTxCmd_pre = s_McuTxCmd_buf;
			s_McuTxCmd_buf = WF_TXINVAL;
			break;
		case WF_MCUSFVER_ACK:
			canan_mcusfver_up(&g_pack_rxhead_arry[MCU_SFVERACK_INDEX]);
			s_McuTxCmd_pre = s_McuTxCmd_buf;
			s_McuTxCmd_buf = WF_TXINVAL;
			break;
		case WF_MCUHDVER_ACK:
			canan_mcuhdver_up(&g_pack_rxhead_arry[MCU_HDVERACK_INDEX]);
			s_McuTxCmd_pre = s_McuTxCmd_buf;
			s_McuTxCmd_buf = WF_TXINVAL;
			break;
		case WF_MCUERRCODE_UP://上报故障数据
			canan_mcuserv_err_up();
			s_McuTxCmd_pre = s_McuTxCmd_buf;
			s_McuTxCmd_buf = WF_TXWAITT;
			break;
		case WF_MCUCHKMODMSG_UP:
			canan_chkmodmsg();
			s_McuTxCmd_pre = s_McuTxCmd_buf;
			s_McuTxCmd_buf = WF_TXINVAL;
			break;
		case WF_MCUWIFICFG_ASK:
			canan_wificfg(WF_PEIWANG_AIRKISS);
			s_McuTxCmd_pre = s_McuTxCmd_buf;
			s_McuTxCmd_buf = WF_TXINVAL;
			break;
		case WF_MCUP1DATA_UP:
			canan_mcuserv_01packt_up(g_wifi_pk1setparam_val);
			s_McuTxCmd_pre = s_McuTxCmd_buf;
			s_McuTxCmd_buf = WF_TXWAITT;
			break;
		case WF_MCUP2DATA_UP:
			canan_mcuserv_02packt_up();
			s_McuTxCmd_pre = s_McuTxCmd_buf;
			s_McuTxCmd_buf = WF_TXWAITT;
			break;
		case WF_MCUP4DATA_UP:
			canan_mcuserv_04packt_up();
			s_McuTxCmd_pre = s_McuTxCmd_buf;
			s_McuTxCmd_buf = WF_TXWAITT;
			break;
		case WF_MCUP5DATA_UP:
			canan_mcuserv_05packt_up();
			s_McuTxCmd_pre = s_McuTxCmd_buf;
			s_McuTxCmd_buf = WF_TXINVAL;
			break;
		case WF_MCUP6DATA_UP:
			canan_mcuserv_06packt_up();
			s_McuTxCmd_pre = s_McuTxCmd_buf;
			s_McuTxCmd_buf = WF_TXINVAL;
			break;
			//			case WF_MCUP7DATA_UP:
			////				canan_mcuserv_07packt_up();
			//			  s_McuTxCmd_pre = s_McuTxCmd_buf;
			//			  s_McuTxCmd_buf = WF_TXWAITT;
			//				break;
#if (WIFIRCV_DATATEST_EN)
		case WF_MCUPDATA_TEST:
			canan_sendnettime_test();
			s_McuTxCmd_pre = s_McuTxCmd_buf;
			s_McuTxCmd_buf = WF_TXINVAL;
			break;
#endif
		case WF_TXWAITT://上报完之后进入这个状态, 等待收到应答包，如果应答包收到，
			s_ResendT_cnt++;
			if (s_ResendT_cnt >= WF_RESEND_TIME) //500ms后重发
			{
				s_ResendT_cnt = 0;
				if (s_Resend_numbers < WF_UARTTxRESEND_NUM)	
				{ // 数据重发3次
					s_McuTxCmd_buf = s_McuTxCmd_pre; // s_McuTxCmd_pre 是记录上一次发送的命令类型
					s_Resend_numbers++;
				}
				else
				{
					s_Resend_numbers = 0;			// 三次都失败就不管了，直接下一条
					s_McuTxCmd_buf = WF_TXPERIODUP;
				}
			}
			break;
		case WF_TXINVAL:			// 收到应答包, 切换到这个状态后，等待200ms，循环发送下一条
			s_TxIntev_cnt++;
			if (s_TxIntev_cnt >= WF_SENDINVER_TIME)	// 200ms
			{
				s_TxIntev_cnt = 0;
				s_McuTxCmd_buf = WF_TXPERIODUP;
			}
			break;
		default:
			s_TxIntev_cnt = 0;
			s_ResendT_cnt = 0;
			s_Resend_numbers = 0;
			s_McuTxCmd_pre = WF_TXPERIODUP;
			s_McuTxCmd_buf = WF_TXPERIODUP;
			break;
		}
	}
	/**/
	if (g_Mcuotaup_step == C_OTAUPCODE_STAR)
	{ // 接收到升级指令
		if (s_McuTxCmd_buf == WF_TXPERIODUP)
		{
			if (!g_wf_ackcmd_L.bytes) // 必须要等所有的数据应答完，才能继续升级操作
			{ // 等待全部的应答数据回复完
				g_Mcuotaup_step = C_OTAUPCODE_READ;
			}
		}
	}
}

/**
 * Function       : wifi_receive_handle
 * Description    :
 * Arguments      : none
 * Return         : none
 */
void wifi_receive_handle(void)
{
	uint16_t i = 0, j = 0;
	uint16_t d_length; // 总的帧长度
	uint8_t d_temp1 = 0;
	uint8_t d_datatype_len; //
	uint16_t d_data_length; // 数据长度
	MCUSERVE_DATA_PACK_T *d_mcuserve_datatype_buf;
	QLEN(&g_wifi_com_info.com_rx_length);
	// 接收数据长度大于等于最小数据长度 8bytes
	if (g_wifi_com_info.com_rx_length >= WIFI_RX_MINDATA_LEN)
	{ //
		for (i = 0; i < g_wifi_com_info.com_rx_length; i++)
		{
			GETQ(&d_temp1, i);
			if ((d_temp1 == WF_FRAME_CODE) && (g_quen_databuf_cnt < QUEN_DATABUF_NUM))
			{
				if (!g_wifi_usr_falg.bits.b_firstcode_ok)
				{ // 头码FE
					g_headre_buf[g_quen_databuf_cnt] = (quen_data_info.quen_Head + i) % QUEN_BUFF_MAX_LEN;
					g_wifi_usr_falg.bits.b_firstcode_ok = 1;
				}
				else
				{ // 尾码FE
					g_tailre_buf[g_quen_databuf_cnt] = (quen_data_info.quen_Head + i + 1) % QUEN_BUFF_MAX_LEN;
					g_quen_databuf_cnt++;
					if (g_quen_databuf_cnt >= QUEN_DATABUF_NUM)
					{
						g_quen_databuf_cnt = 0;
					}
					g_wifi_usr_falg.bits.b_firstcode_ok = 0;
				}
			}
		}
		if (g_quen_databuf_cnt > 0)
		{
			quen_data_info.quen_Head = (g_tailre_buf[g_quen_databuf_cnt - 1]) % QUEN_BUFF_MAX_LEN;
			if ((g_quen_databuf_cnt <= QUEN_DATABUF_NUM) && (g_tailre_buf[g_quen_databuf_cnt - 1] == quen_data_info.quen_Tail))
			{
				quen_data_info.quen_Head = quen_data_info.quen_Tail;
			}
		}
	}
	/*接收数据成功，处理*/
	if (g_quen_dealdata_cnt < g_quen_databuf_cnt)
	{
		d_length = (QUEN_BUFF_MAX_LEN + g_tailre_buf[g_quen_dealdata_cnt] - g_headre_buf[g_quen_dealdata_cnt]) % QUEN_BUFF_MAX_LEN;
		s_rxprocess_len = d_length;
		for (i = 0; i <= d_length; i++)
		{
			if (g_tailre_buf[g_quen_dealdata_cnt] == g_headre_buf[g_quen_dealdata_cnt])
			{ // kong
				__NOP;
			}
			else if (d_length < (i + 1))
			{
				__NOP;
			}
			else
			{
				j = (g_headre_buf[g_quen_dealdata_cnt] + 1 + i) % QUEN_BUFF_MAX_LEN;
				g_wifi_com_info.rx_databuf[i] = quen_data_info.quen_Buff[j];
			}
		}
		/*解码接收到的数据*/
		g_wifi_rxdecode_len = rxdecode_deal_fun(g_wifi_rxdecode_buf, g_wifi_com_info.rx_databuf, &s_rxprocess_len);

		if (g_wifi_rxdecode_len >= WIFI_RX_MINDATA_LEN)
		{ // 数据误码导致长度不对
			s_u8buf_1 = wifi_chcksum_cal(&g_wifi_rxdecode_buf[1], g_wifi_rxdecode_len - 3);
			if (g_wifi_rxdecode_buf[g_wifi_rxdecode_len - 2] == s_u8buf_1)
			{ // 校验码正确
				s_comdel_u16buf.bytes.low = g_wifi_rxdecode_buf[1];
				s_comdel_u16buf.bytes.high = g_wifi_rxdecode_buf[2];
				s_u16buf_2 = s_comdel_u16buf.uniWord;
				if (s_u16buf_2 == g_wifi_rxdecode_len - 2)
				{ // 长度正确
					if (g_wifi_rxdecode_buf[4] >= (0x80 + WF_CMD_TYPE_MCUTOMODE))
					{ // 是应答包, 0x80 + 命令类型
						g_ackfram_info.wf_fram_head = (WF_ACKFRAM_HEAD_T *)g_wifi_rxdecode_buf;

						switch (g_ackfram_info.wf_fram_head->wf_ackfram_cmd)
						{
						case (0x80 + WF_CMD_TYPE_MODETOMCU):
							/*模块到MCU*/
							g_ackfram_info.data_buf = g_wifi_rxdecode_buf + WF_ACKMODEFRAM_DATAST;
							if ((*g_ackfram_info.data_buf) == WF_ACK_DATAOK)
							{
								if (s_McuTxCmd_buf == WF_TXWAITT)
								{
									s_McuTxCmd_buf = WF_TXINVAL;
								}
							}
							break;
						case (0x80 + WF_CMD_TYPE_SERVTOMCU_T1):
							/*服务器到MCU*/
							g_ackfram_info.data_buf = g_wifi_rxdecode_buf + WF_ACKSERVEFRAM_DATAST;
							if ((*g_ackfram_info.data_buf) == WF_ACK_DATAOK)
							{
								if (s_McuTxCmd_buf == WF_TXWAITT)
								{
									s_McuTxCmd_buf = WF_TXINVAL;
								}
							}

							break;
						default:
							/*出错*/

							break;
						}
						/*清断网计时时间*/
						s_wf_lose_time_cnt = 0;
						g_allother_usr_flag.bits.g_f_wifi_lostline = 0;
					}
					else
					{ // 正常发送包
						g_normalfram_info.wf_fram_head = (WF_NORMALFRAM_HEAD_T *)g_wifi_rxdecode_buf;
						switch (g_normalfram_info.wf_fram_head->wf_frame_cmd)
						{
						case WF_CMD_TYPE_MODETOMCU:
							/*模块到MCU*/
							g_normalfram_info.databuf = g_wifi_rxdecode_buf + WF_NFRAM_DATAST;
							d_data_length = g_wifi_rxdecode_len - WIFI_RX_MINDATA_LEN;
							while (d_data_length)
							{ // 解析数据
								d_datatype_len = *(g_normalfram_info.databuf + 1);
								switch (*(g_normalfram_info.databuf))
								{
								case MODTMCU_MSGTYPE_CNNSTA:
									g_wfmode_cnnsta.bytes.high = *(g_normalfram_info.databuf + 2);
									g_wfmode_cnnsta.bytes.low = *(g_normalfram_info.databuf + 3);
									if ((g_wfmode_cnnsta.bytes.high & WF_CNN_ONLINE) == WF_CNN_ONLINE)
									{ // 联网成功
										g_wifi_usr_falg.bits.b_wfcnn_ok = 1;
									}
									else
									{ // 联网失败
										g_wifi_usr_falg.bits.b_wfcnn_ok = 0;
									}
									/*模组处于厂测模式*/
									if (g_wfmode_cnnsta.bytes.high & WF_CNNSTA_ISINFACTEST)
									{
										g_wifi_usr_extfalg.bits.b_wf_infactorymode = 1;
									}
									else
									{
										g_wifi_usr_extfalg.bits.b_wf_infactorymode = 0;
									}
									g_wf_ackcmd_L.bits.b_mcumod_ack = 1;
									g_pack_rxindex_arry[MCU_MODDATAACK_INDEX] = g_normalfram_info.wf_fram_head->wf_frame_packindex;
									break;
								case MODTMCU_MSGTYPE_2GIMEI:
									for (i = 0; i < WF_2GMIEI_LEN; i++)
									{
										g_2gimei[i] = *(g_normalfram_info.databuf + 2 + i);
									}
									g_wf_ackcmd_L.bits.b_mcumod_ack = 1;
									g_pack_rxindex_arry[MCU_MODDATAACK_INDEX] = g_normalfram_info.wf_fram_head->wf_frame_packindex;
									s_4Gmodeinfo_cnt++;
									break;
								case MODTMCU_MSGTYPE_2GIMSI:
									g_2gimsi_length = d_datatype_len;
									for (i = 0; i < d_datatype_len; i++)
									{
										g_2gimsi[i] = *(g_normalfram_info.databuf + 2 + i);
									}
									g_wf_ackcmd_L.bits.b_mcumod_ack = 1;
									g_pack_rxindex_arry[MCU_MODDATAACK_INDEX] = g_normalfram_info.wf_fram_head->wf_frame_packindex;
									s_4Gmodeinfo_cnt++;
									break;
								case MODTMCU_MSGTYPE_2GBSMSG:
									for (i = 0; i < sizeof(WF_2GBS_MSG_T); i++)
									{
										*((uint8_t *)(&g_2gmsg) + 1) = *(g_normalfram_info.databuf + 2 + i);
									}
									g_wf_ackcmd_L.bits.b_mcumod_ack = 1;
									g_pack_rxindex_arry[MCU_MODDATAACK_INDEX] = g_normalfram_info.wf_fram_head->wf_frame_packindex;
									break;
								case MODTMCU_MSGTYPE_MODERSSI:
									WF_2G_RSSI = *(g_normalfram_info.databuf + 2);
									g_wf_ackcmd_L.bits.b_mcumod_ack = 1;
									g_pack_rxindex_arry[MCU_MODDATAACK_INDEX] = g_normalfram_info.wf_fram_head->wf_frame_packindex;
									break;
								case MODTMCU_MSGTYPE_GETMCUPK:
									/*获取MCU的PK值*/
									d_datatype_len = 0; // 没有数据包
									g_wf_ackcmd_L.bits.b_mcupk_ack = 1;
									g_wf_ackcmd_L.bits.b_mcusfver_ack = 1;
									g_wf_ackcmd_L.bits.b_mcuhdver_ack = 1;
									g_pack_rxhead_arry[MCU_PKACK_INDEX].wf_frame_cmd = g_normalfram_info.wf_fram_head->wf_frame_cmd;
									g_pack_rxhead_arry[MCU_PKACK_INDEX].wf_frame_len = g_normalfram_info.wf_fram_head->wf_frame_len;
									g_pack_rxhead_arry[MCU_PKACK_INDEX].wf_frame_packindex = g_normalfram_info.wf_fram_head->wf_frame_packindex;
									g_pack_rxhead_arry[MCU_PKACK_INDEX].wf_frame_prop = g_normalfram_info.wf_fram_head->wf_frame_prop;
									g_pack_rxhead_arry[MCU_PKACK_INDEX].wf_frame_startcode = g_normalfram_info.wf_fram_head->wf_frame_startcode;
									break;
								case MODTMCU_MSGTYPE_OTAUPMSG:	// 升级指令 0x01:MCU升级   0x02：模块升级  0x03:模块升级结束
									WF_2G_otacmd = *(g_normalfram_info.databuf + 2);
									g_wf_ackcmd_L.bits.b_mcumod_ack = 1;
									g_pack_rxindex_arry[MCU_MODDATAACK_INDEX] = g_normalfram_info.wf_fram_head->wf_frame_packindex;
									break;
								case MODTMCU_MSGTYPE_MODEHARDVER:
									for (i = 0; i < WF_MODEHARDVER_LEN; i++)
									{
										WF_modehardver[i] = *(g_normalfram_info.databuf + 2 + i);
									}
									g_wf_ackcmd_L.bits.b_mcumod_ack = 1;
									g_pack_rxindex_arry[MCU_MODDATAACK_INDEX] = g_normalfram_info.wf_fram_head->wf_frame_packindex;
									s_4Gmodeinfo_cnt++;
									break;
								case MODTMCU_MSGTYPE_MCUTESTMSG:
									/*上报 MCU的测试信息*/

									break;
								case MODTMCU_MSGTYPE_MCUSOFTVER:
									/*上报MCU的软件版本*/
									d_datatype_len = 0; // 没有数据包
									g_wf_ackcmd_L.bits.b_mcusfver_ack = 1;
									g_pack_rxhead_arry[MCU_SFVERACK_INDEX].wf_frame_cmd = g_normalfram_info.wf_fram_head->wf_frame_cmd;
									g_pack_rxhead_arry[MCU_SFVERACK_INDEX].wf_frame_len = g_normalfram_info.wf_fram_head->wf_frame_len;
									g_pack_rxhead_arry[MCU_SFVERACK_INDEX].wf_frame_packindex = g_normalfram_info.wf_fram_head->wf_frame_packindex;
									g_pack_rxhead_arry[MCU_SFVERACK_INDEX].wf_frame_prop = g_normalfram_info.wf_fram_head->wf_frame_prop;
									g_pack_rxhead_arry[MCU_SFVERACK_INDEX].wf_frame_startcode = g_normalfram_info.wf_fram_head->wf_frame_startcode;
									break;
								case MODTMCU_MSGTYPE_MODESOFTVER:
									for (i = 0; i < WF_MODESOFTVER_LEN; i++)
									{
										WF_modesofver[i] = *(g_normalfram_info.databuf + 2 + i);
									}
									g_wf_ackcmd_L.bits.b_mcumod_ack = 1;
									g_pack_rxindex_arry[MCU_MODDATAACK_INDEX] = g_normalfram_info.wf_fram_head->wf_frame_packindex;
									s_4Gmodeinfo_cnt++;
									break;
								case MODTMCU_MSGTYPE_MODEICCID:
									for (i = 0; i < WF_NODEICCID_LEN; i++)
									{
										WF_modeiccid[i] = *(g_normalfram_info.databuf + 2 + i);
									}
									g_wf_ackcmd_L.bits.b_mcumod_ack = 1;
									g_pack_rxindex_arry[MCU_MODDATAACK_INDEX] = g_normalfram_info.wf_fram_head->wf_frame_packindex;
									break;
								default:
									break;
								}
								if (d_datatype_len > 0)
								{																 // 有数据包
									if ((*(g_normalfram_info.databuf + 1) + 2) <= d_data_length) // 包含数据类型和长度所以-2
									{															 // 数据长度
										d_data_length -= (d_datatype_len + 2);
										g_normalfram_info.databuf = g_normalfram_info.databuf + d_datatype_len + 2;
									}
									else
									{
										d_data_length = 0;
										break;
									}
								}
								else
								{
									// 没有数据包
									if (d_data_length > 0)
									{
										d_data_length -= 1;
										g_normalfram_info.databuf = g_normalfram_info.databuf + 1;
									}
								}
							}
							if (s_4Gmodeinfo_cnt >= 4)
							{ // 所需要的模块信息已经全部搜集完成
								s_4Gmodeinfo_cnt = 4;
								g_wifi_usr_falg.bits.b_2G_info_getok = 1;
							}

							break;
						case WF_CMD_TYPE_SERVTOMCU_T1:
							/*服务到MCU*/
							d_mcuserve_datatype_buf = (MCUSERVE_DATA_PACK_T *)(g_wifi_rxdecode_buf + WF_NFRAM_DATAST);
							g_normalfram_info.databuf = g_wifi_rxdecode_buf + WF_SERVFRAM_DATAST;
							d_data_length = g_wifi_rxdecode_len - WF_SERVFRAM_DATAST - 2;
							//              if (string_cmp_fun(,d_mcuserve_datatype_buf->unique_id,8))
							{ // 比较MAC
								if (d_mcuserve_datatype_buf->product_spec == WF_PROC_COMMERCIALWATERPUR)
								{ // 对应的机型是对的
									switch (d_mcuserve_datatype_buf->data_type)
									{
									case MUCSERVE_MSGTYPE_01GETPARA:
										/*获取参数*/

										break;
									case MCUSERVE_MSGTYPE_04APPLET:

										break;
									case MCUSERVE_MSGTYPE_05USRPARA:
										//												while(d_data_length)
										//												{//解析数据
										//													d_datatype_len = *(g_normalfram_info.databuf+1);
										//
										//												}
										switch (*(g_normalfram_info.databuf))
										{
										case MCUSERVE_05PK_ID_FLITERRST:
											g_wifi_resetcmd.bytes = *(g_normalfram_info.databuf + 2); // 滤芯复位
											g_wf_dataup_L.bits.b_mcup5data_up = 1;	// 5号数据包上报
											break;
										default:
											break;
										}
										break;
									case MCUSERVE_MSGTYPE_06USROPT:
										/*06数据包*/
										while (d_data_length)
										{ // 解析数据
											d_datatype_len = *(g_normalfram_info.databuf + 1);
											switch (*(g_normalfram_info.databuf))
											{
											case MCUSERVE_06PK_ID_STERIGERBTN:
												/*自动息屏屏蔽*/
												g_wifi_autodisled = *(g_normalfram_info.databuf + 2);
												g_wifi_usr_extfalg.bits.b_06pk_autodisleden = 1;
												g_wf_dataup_L.bits.b_mcup6data_up = 1;
												break;
											case MCUSERVE_06PK_ID_HANDCLR:
												//															g_wifi_clrcmd = *(g_normalfram_info.databuf + 2);
												if (*(g_normalfram_info.databuf + 2))
												{ // 开冲洗
													g_WIFIAPP_f.bits.b_Wifi_cmd_clropen = 1;
													g_WIFIAPP_f.bits.b_Wifi_cmd_clrclose = 0;
												}
												else
												{ // 关冲洗
													g_WIFIAPP_f.bits.b_Wifi_cmd_clropen = 0;
													g_WIFIAPP_f.bits.b_Wifi_cmd_clrclose = 1;
												}
												break;
											case MCUSERVE_06PK_ID_FLGOODSWARN:
												g_wifi_flgoods_warn = *(g_normalfram_info.databuf + 2);
												g_wifi_usr_falg.bits.b_06pk_flgoodswarn = 1;
												g_wf_dataup_L.bits.b_mcup6data_up = 1;
												break;
											default:
												break;
											}
											if (d_datatype_len > 0)
											{																 // 有数据包
												if ((*(g_normalfram_info.databuf + 1) + 2) <= d_data_length) // 包含数据类型和长度所以-2
												{															 // 数据长度
													d_data_length -= (d_datatype_len + 2);
													g_normalfram_info.databuf = g_normalfram_info.databuf + d_datatype_len + 2;
												}
												else
												{
													d_data_length = 0;
													break;
												}
											}
											else
											{
												// 没有数据包
												if (d_data_length > 0)
												{
													d_data_length -= 1;
													g_normalfram_info.databuf = g_normalfram_info.databuf + 1;
												}
											}
										}
										if (g_wf_dataup_L.bits.b_mcup6data_up)
										{
											g_pack_rxhead_arry[MCU_PACK6_INDEX].wf_frame_cmd = g_normalfram_info.wf_fram_head->wf_frame_cmd;
											g_pack_rxhead_arry[MCU_PACK6_INDEX].wf_frame_len = g_normalfram_info.wf_fram_head->wf_frame_len;
											g_pack_rxhead_arry[MCU_PACK6_INDEX].wf_frame_packindex = g_normalfram_info.wf_fram_head->wf_frame_packindex;
											g_pack_rxhead_arry[MCU_PACK6_INDEX].wf_frame_prop = g_normalfram_info.wf_fram_head->wf_frame_prop;
											g_pack_rxhead_arry[MCU_PACK6_INDEX].wf_frame_startcode = g_normalfram_info.wf_fram_head->wf_frame_startcode;
										}
										break;
									case MCUSERVE_MSGTYPE_07SERVESET:

										break;
									case MCUSERVE_MSGTYPE_0BNETTIMESERVE:
										/*获取网络时间*/
										d_datatype_len = *(g_normalfram_info.databuf + 1);
										if (d_datatype_len == 6)
										{
											for (i = 0; i < 6; i++)
											{
												g_wf_nettime_info.timedata_buf[i] = *(g_normalfram_info.databuf + 2 + i);
											}
											/**/
											if (s_McuTxCmd_buf == WF_TXWAITT)
											{
												s_McuTxCmd_buf = WF_TXINVAL;
											}
											g_wifi_usr_falg.bits.b_wfgetnettime_ok = 1;
											g_wf_ackcmd_L.bits.b_mcurcv_test = 1;
										}
										break;
									default:
										break;
									}
								}
							}

							break;
						default:
							break;
						}
						/*清断网计时时间*/
						s_wf_lose_time_cnt = 0;
						g_allother_usr_flag.bits.g_f_wifi_lostline = 0;
					}
				}
				else
				{ // 长度不对
				}
				s_wifi_disconnect_cnt = 0;
			}
			else
			{ // 校验错误
				__NOP;
			}
		}
		else
		{ // 数据误码，导致长度出错
			__NOP;
		}
		g_quen_dealdata_cnt++;
		if (g_quen_dealdata_cnt >= g_quen_databuf_cnt)
		{
			g_headre_buf[0] = g_tailre_buf[g_quen_dealdata_cnt - 1];
			if (g_quen_databuf_cnt)
				quen_data_info.quen_Head = (g_tailre_buf[g_quen_databuf_cnt - 1]) % QUEN_BUFF_MAX_LEN;
			g_quen_dealdata_cnt = 0;
			g_quen_databuf_cnt = 0;
		}
	}
	QLEN(&g_wifi_com_info.com_rx_length);
	if (g_wifi_com_info.com_rx_length >= (QUEN_BUFF_MAX_LEN - 1))
	{
		g_quen_dealdata_cnt = 0;
		g_quen_databuf_cnt = 0;
		quen_data_info.quen_Head = quen_data_info.quen_Tail;
	}
}

/**
 * Function       : wifi_ram_init
 * Description    : 暂时未调用
 * Arguments      : none
 * Return         : none
 */
void wifi_disconnect_delay(void)
{
	s_wifi_disconnect_cnt++;
	if (s_wifi_disconnect_cnt >= WIFI_UART_DISCONENCT_TIME)
	{
		quen_data_info.quen_Head = quen_data_info.quen_Tail;
		g_quen_databuf_cnt = 0;
		g_quen_dealdata_cnt = 0;
		g_headre_buf[g_quen_dealdata_cnt] = quen_data_info.quen_Head;
	}
}

/**
 * Function       : wifi_ram_init
 * Description    :
 * Arguments      : none
 * Return         : none
 */
void wifi_ram_init(void)
{
	INITQ();
	g_wifi_com_info.comm_rx_cnt = 0;
	g_wifi_com_info.comm_tx_cnt = 0;
	g_wifi_com_info.com_tx_length = 0;
	g_wifi_com_info.com_rx_length = 0;
	g_wifi_com_info.rx_databuf = g_wifi_rxdata_buf;
	g_wifi_com_info.tx_databuf = g_wifi_txdata_buf;
}

/**
 * Function       : canan_productkey_up
 * Description    : 发送MCU的PK值
 * Arguments      : none
 * Return         : none
 */
void canan_productkey_up(WF_NORMALFRAM_HEAD_T *d_framhead)
{
	uint16_t d_len_temp;
	uint8_t d_chksum_temp;
	WF_DATA_PACK_T tvl_datatemp;
	d_len_temp = WF_NFRAM_DATAST;
	g_wifi_txdecode_buf[0] = WF_FRAME_CODE;					 //.头码
	g_wifi_txdecode_buf[3] = d_framhead->wf_frame_packindex; // 系列号
	g_wifi_txdecode_buf[4] = WF_PROP_VAL;					 // 属性
	g_wifi_txdecode_buf[5] = WF_CMD_TYPE_MCUTOMODE;			 // 命令类别
	/*添加PK数据*/
	tvl_datatemp.data_msgtype = MCUMOD_MSGTYPE_PRODUCTKEY;
	tvl_datatemp.data_len = sizeof(c_mcu_pk_str);
	tvl_datatemp.data_len -= 1; // 去掉字符串结尾\0
	tvl_datatemp.data_buf = (uint8_t *)c_mcu_pk_str;
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;
	/*添加校验码+尾码+发送长度*/
	g_wifi_txdecode_buf[1] = (uint8_t)(d_len_temp >> 8);
	g_wifi_txdecode_buf[2] = (uint8_t)(d_len_temp);
	d_chksum_temp = wifi_chcksum_cal(&g_wifi_txdecode_buf[1], d_len_temp - 1);
	g_wifi_txdecode_buf[d_len_temp] = d_chksum_temp;
	d_len_temp += 1;
	g_wifi_txdecode_buf[d_len_temp] = WF_FRAME_CODE;
	d_len_temp += 1;
	// 转码
	g_wifi_com_info.com_tx_length = txdecode_deal_fun(g_wifi_com_info.tx_databuf, g_wifi_txdecode_buf, &d_len_temp);
	canan_senddata_en();
}

/**
 * Function       : canan_mcusfver_up
 * Description    : 发送MCU软件版本
 * Arguments      : none
 * Return         : none
 */
void canan_mcusfver_up(WF_NORMALFRAM_HEAD_T *d_framhead)
{
	uint16_t d_len_temp;
	uint8_t d_chksum_temp;
	WF_DATA_PACK_T tvl_datatemp;
	d_len_temp = WF_NFRAM_DATAST;
	g_wifi_txdecode_buf[0] = WF_FRAME_CODE; //.头码
	g_pack_txindex_arry[WF_CMD_TYPE_MCUTOMODE]++;
	if (g_pack_txindex_arry[WF_CMD_TYPE_MCUTOMODE] >= 255)
	{
		g_pack_txindex_arry[WF_CMD_TYPE_MCUTOMODE] = 0;
	}
	g_wifi_txdecode_buf[3] = d_framhead->wf_frame_packindex; // 系列号
	g_wifi_txdecode_buf[3] = g_pack_txindex_arry[WF_CMD_TYPE_MCUTOMODE];
	g_wifi_txdecode_buf[4] = WF_PROP_VAL;			// 属性
	g_wifi_txdecode_buf[5] = WF_CMD_TYPE_MCUTOMODE; // 命令类别
	/*添加PK数据*/
	tvl_datatemp.data_msgtype = MCUMOD_MSGTYPE_MCUSOFTVER;
	tvl_datatemp.data_len = sizeof(c_mcu_softver_string);
	tvl_datatemp.data_buf = (uint8_t *)c_mcu_softver_string;
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;
	/*添加校验码+尾码*/
	g_wifi_txdecode_buf[1] = (uint8_t)(d_len_temp >> 8);
	g_wifi_txdecode_buf[2] = (uint8_t)(d_len_temp);
	d_chksum_temp = wifi_chcksum_cal(&g_wifi_txdecode_buf[1], d_len_temp - 1);
	g_wifi_txdecode_buf[d_len_temp] = d_chksum_temp;
	d_len_temp += 1;
	g_wifi_txdecode_buf[d_len_temp] = WF_FRAME_CODE;
	d_len_temp += 1;
	// 转码
	g_wifi_com_info.com_tx_length = txdecode_deal_fun(g_wifi_com_info.tx_databuf, g_wifi_txdecode_buf, &d_len_temp);
	canan_senddata_en();
}

/**
 * Function       : canan_mcuhdver_up
 * Description    : 发送MCU硬件版本
 * Arguments      : none
 * Return         : none
 */
void canan_mcuhdver_up(WF_NORMALFRAM_HEAD_T *d_framhead)
{
	uint16_t d_len_temp;
	uint8_t d_chksum_temp;
	WF_DATA_PACK_T tvl_datatemp;
	d_len_temp = WF_NFRAM_DATAST;
	g_wifi_txdecode_buf[0] = WF_FRAME_CODE; //.头码
	g_pack_txindex_arry[WF_CMD_TYPE_MCUTOMODE]++;
	if (g_pack_txindex_arry[WF_CMD_TYPE_MCUTOMODE] >= 255)
	{
		g_pack_txindex_arry[WF_CMD_TYPE_MCUTOMODE] = 0;
	}
	g_wifi_txdecode_buf[3] = g_pack_txindex_arry[WF_CMD_TYPE_MCUTOMODE]; // 系列号
	g_wifi_txdecode_buf[4] = WF_PROP_VAL;								 // 属性
	g_wifi_txdecode_buf[5] = WF_CMD_TYPE_MCUTOMODE;						 // 命令类别
	/*添加PK数据*/
	tvl_datatemp.data_msgtype = MCUMOD_MSGTYPE_MCUHARDVER;
	tvl_datatemp.data_len = sizeof(c_pcb_hardver_strung);
	tvl_datatemp.data_buf = (uint8_t *)c_pcb_hardver_strung;
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;
	/*添加校验码+尾码*/
	g_wifi_txdecode_buf[1] = (uint8_t)(d_len_temp >> 8);
	g_wifi_txdecode_buf[2] = (uint8_t)(d_len_temp);
	d_chksum_temp = wifi_chcksum_cal(&g_wifi_txdecode_buf[1], d_len_temp - 1);
	g_wifi_txdecode_buf[d_len_temp] = d_chksum_temp;
	d_len_temp += 1;
	g_wifi_txdecode_buf[d_len_temp] = WF_FRAME_CODE;
	d_len_temp += 1;
	// 转码
	g_wifi_com_info.com_tx_length = txdecode_deal_fun(g_wifi_com_info.tx_databuf, g_wifi_txdecode_buf, &d_len_temp);
	canan_senddata_en();
}

/**
 * Function       : canan_chkmodmsg 用于心跳包
 * Description    : 获取模块信息
 * Arguments      : none
 * Return         : none
 */
void canan_chkmodmsg(void)
{
	uint16_t d_len_temp;
	uint8_t d_chksum_temp;
	WF_DATA_PACK_T tvl_datatemp;
	d_len_temp = WF_NFRAM_DATAST;
	g_wifi_txdecode_buf[0] = WF_FRAME_CODE; //.头码
	g_pack_txindex_arry[WF_CMD_TYPE_MCUTOMODE]++;
	if (g_pack_txindex_arry[WF_CMD_TYPE_MCUTOMODE] >= 255)
	{
		g_pack_txindex_arry[WF_CMD_TYPE_MCUTOMODE] = 0;
	}
	g_wifi_txdecode_buf[3] = g_pack_txindex_arry[WF_CMD_TYPE_MCUTOMODE]; // 系列号
	g_wifi_txdecode_buf[4] = WF_PROP_VAL;								 // 属性
	g_wifi_txdecode_buf[5] = WF_CMD_TYPE_MCUTOMODE;						 // 命令类别
	/*添加PK数据*/
	tvl_datatemp.data_msgtype = MCUMOD_MSGTYPE_GETMODMSG;
	tvl_datatemp.data_len = 0;
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += 1;
	/*添加校验码+尾码*/
	g_wifi_txdecode_buf[1] = (uint8_t)(d_len_temp >> 8);
	g_wifi_txdecode_buf[2] = (uint8_t)(d_len_temp);
	d_chksum_temp = wifi_chcksum_cal(&g_wifi_txdecode_buf[1], d_len_temp - 1);
	g_wifi_txdecode_buf[d_len_temp] = d_chksum_temp;
	d_len_temp += 1;
	g_wifi_txdecode_buf[d_len_temp] = WF_FRAME_CODE;
	d_len_temp += 1;
	// 转码
	g_wifi_com_info.com_tx_length = txdecode_deal_fun(g_wifi_com_info.tx_databuf, g_wifi_txdecode_buf, &d_len_temp);
	canan_senddata_en();
}

/**
 * Function       : canan_wificfg 配网用于强制退出模块的产测模式
 * Description    : MCU设置WIFI模块进入配置模式
 * Arguments      : none
 * Return         : none
 */
void canan_wificfg(uint8_t wifi_cfg_type)
{
	uint16_t d_len_temp;
	uint8_t d_chksum_temp;
	WF_DATA_PACK_T tvl_datatemp;
	d_len_temp = WF_NFRAM_DATAST;
	g_wifi_txdecode_buf[0] = WF_FRAME_CODE; //.头码
	g_pack_txindex_arry[WF_CMD_TYPE_MCUTOMODE]++;
	if (g_pack_txindex_arry[WF_CMD_TYPE_MCUTOMODE] >= 255)
	{
		g_pack_txindex_arry[WF_CMD_TYPE_MCUTOMODE] = 0;
	}
	g_wifi_txdecode_buf[3] = g_pack_txindex_arry[WF_CMD_TYPE_MCUTOMODE]; // 系列号
	g_wifi_txdecode_buf[4] = WF_PROP_VAL;								 // 属性
	g_wifi_txdecode_buf[5] = WF_CMD_TYPE_MCUTOMODE;						 // 命令类别
	/*添加PK数据*/
	tvl_datatemp.data_msgtype = MCUMOD_MSGTYPE_SETDISTTRIBUTENET;
	tvl_datatemp.data_len = 1;
	tvl_datatemp.data_buf = (uint8_t *)(&wifi_cfg_type);
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;
	/*添加校验码+尾码*/
	g_wifi_txdecode_buf[1] = (uint8_t)(d_len_temp >> 8);
	g_wifi_txdecode_buf[2] = (uint8_t)(d_len_temp);
	d_chksum_temp = wifi_chcksum_cal(&g_wifi_txdecode_buf[1], d_len_temp - 1);
	g_wifi_txdecode_buf[d_len_temp] = d_chksum_temp;
	d_len_temp += 1;
	g_wifi_txdecode_buf[d_len_temp] = WF_FRAME_CODE;
	d_len_temp += 1;
	// 转码
	g_wifi_com_info.com_tx_length = txdecode_deal_fun(g_wifi_com_info.tx_databuf, g_wifi_txdecode_buf, &d_len_temp);
	canan_senddata_en();
}

/**
 * Function       : canan_mcuserv_01packt_up
 * Description    : MCU -> 业务服务器 -> 商用净水机 -> 01 -> setting -> xxx
 * Arguments      : none
 * Return         : none
 */
void canan_mcuserv_01packt_up(uint8_t setparam_cmd)
{
	uint16_t d_len_temp;
	uint8_t i;
	uint8_t d_chksum_temp;
	WF_DATA_PACK_T tvl_datatemp;
	d_len_temp = WF_NFRAM_DATAST;
	g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2]++;
	if (g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2] >= 255)
	{
		g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2] = 0;
	}
	g_wifi_txdecode_buf[3] = g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2]; // 系列号
	g_wifi_txdecode_buf[4] = WF_PROP_VAL;										// 属性
	g_wifi_txdecode_buf[5] = WF_CMD_TYPE_MCUTOCUSTSERV_T2;						// 命令类别
	/*添加唯一码*/
	for (i = 0; i < 8; i++)
	{
		g_wifi_txdecode_buf[WF_NFRAM_DATAST + i] = g_unimac[i];
	}
	/*添加产品类型*/
	g_wifi_txdecode_buf[14] = WF_PROC_COMMERCIALWATERPUR;
	/*添加数据包类型*/
	g_wifi_txdecode_buf[15] = MUCSERVE_MSGTYPE_01GETPARA;
	d_len_temp = WF_SERVFRAM_DATAST;
	/*添加TLV数据. 获取参数命令*/
	tvl_datatemp.data_msgtype = MCUSERVE_01PACKT_ID_SET;
	tvl_datatemp.data_len = 1;
	tvl_datatemp.data_buf = (uint8_t *)(&setparam_cmd);
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;
	/*添加校验码+尾码*/
	g_wifi_txdecode_buf[1] = (uint8_t)(d_len_temp >> 8);
	g_wifi_txdecode_buf[2] = (uint8_t)(d_len_temp);
	d_chksum_temp = wifi_chcksum_cal(&g_wifi_txdecode_buf[1], d_len_temp - 1);
	g_wifi_txdecode_buf[d_len_temp] = d_chksum_temp;
	d_len_temp += 1;
	g_wifi_txdecode_buf[d_len_temp] = WF_FRAME_CODE;
	d_len_temp += 1;
	// 转码
	g_wifi_com_info.com_tx_length = txdecode_deal_fun(g_wifi_com_info.tx_databuf, g_wifi_txdecode_buf, &d_len_temp);
	canan_senddata_en();
}

/**
 * Function       : canan_mcuserv_02packt_up
 * Description    : MCU -> 业务服务器 -> 商用净水机 -> 02 -> 设备参数上报 -> 03|04|05|06|09|0A
 * Arguments      : none
 * Return         : none
 */
void canan_mcuserv_02packt_up(void)
{
	uint16_t d_len_temp;
	uint8_t i;
	uint8_t d_chksum_temp;
	WF_DATA_PACK_T tvl_datatemp;
	d_len_temp = WF_NFRAM_DATAST;
	g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2]++;
	if (g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2] >= 255)
	{
		g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2] = 0;
	}
	g_wifi_txdecode_buf[3] = g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2]; // 系列号
	g_wifi_txdecode_buf[4] = WF_PROP_VAL;										// 属性
	g_wifi_txdecode_buf[5] = WF_CMD_TYPE_MCUTOCUSTSERV_T2;						// 命令类别
	/*添加唯一码*/
	for (i = 0; i < 8; i++)
	{
		g_wifi_txdecode_buf[WF_NFRAM_DATAST + i] = g_unimac[i];
	}
	/*添加产品类型*/
	g_wifi_txdecode_buf[14] = WF_PROC_COMMERCIALWATERPUR;
	/*添加数据包类型*/
	g_wifi_txdecode_buf[15] = MCUSERVE_MSGTYPE_02CUSTOMSERVE;
	d_len_temp = WF_SERVFRAM_DATAST;
	/*添加TLV数据. 主板软件版本*/
	tvl_datatemp.data_msgtype = MCUSERVE_02PK_ID_MCUSV;
	tvl_datatemp.data_len = sizeof(c_mcu_softver_string);
	tvl_datatemp.data_buf = (uint8_t *)c_mcu_softver_string;
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;
	/*添加TLV数据. 主板硬件版本*/
	tvl_datatemp.data_msgtype = MCUSERVE_02PK_ID_MCUHV;
	tvl_datatemp.data_len = sizeof(c_pcb_hardver_strung);
	tvl_datatemp.data_buf = (uint8_t *)c_pcb_hardver_strung;
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;
	/*添加TLV数据. 模块软件版本*/
	tvl_datatemp.data_msgtype = MCUSERVE_02PK_ID_MODESV;
	tvl_datatemp.data_len = WF_MODESOFTVER_LEN;
	tvl_datatemp.data_buf = (uint8_t *)WF_modesofver;
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;
	/*添加TLV数据. 模块硬件版本*/
	tvl_datatemp.data_msgtype = MCUSERVE_02PK_ID_MODEHV;
	tvl_datatemp.data_len = WF_MODEHARDVER_LEN;
	tvl_datatemp.data_buf = (uint8_t *)WF_modehardver;
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;
	/*添加TLV数据. 2G模块的IMEI*/
	tvl_datatemp.data_msgtype = MCUSERVE_02PK_ID_2GIMEI;
	tvl_datatemp.data_len = WF_2GMIEI_LEN;
	tvl_datatemp.data_buf = (uint8_t *)g_2gimei;
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;
	/*添加TLV数据. 2G模块的IMSI*/
	tvl_datatemp.data_msgtype = MCUSERVE_02PK_ID_2GIMSI;
	tvl_datatemp.data_len = g_2gimsi_length;
	tvl_datatemp.data_buf = (uint8_t *)g_2gimsi;
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;
	/*添加校验码+尾码*/
	g_wifi_txdecode_buf[1] = (uint8_t)(d_len_temp >> 8);
	g_wifi_txdecode_buf[2] = (uint8_t)(d_len_temp);
	d_chksum_temp = wifi_chcksum_cal(&g_wifi_txdecode_buf[1], d_len_temp - 1);
	g_wifi_txdecode_buf[d_len_temp] = d_chksum_temp;
	d_len_temp += 1;
	g_wifi_txdecode_buf[d_len_temp] = WF_FRAME_CODE;
	d_len_temp += 1;
	// 转码
	g_wifi_com_info.com_tx_length = txdecode_deal_fun(g_wifi_com_info.tx_databuf, g_wifi_txdecode_buf, &d_len_temp);
	canan_senddata_en();
}

/**
 * Function       : canan_mcuserv_04packt_up
 * Description    : MCU -> 业务服务器 -> 商用净水机 -> 04 -> 小程序设备显示 -> 02|04|07|08|0d|0f|10|15-1A|38|4C
 * Arguments      : none
 * Return         : none
 */
void canan_mcuserv_04packt_up(void)
{
	uint16_t d_len_temp;
	uint8_t i;
	uint8_t d_chksum_temp;
	uint32_t d_worddata_temp = 0;
	uint16_t d_hworddata_temp = 0;
	//	uint32_t d_worddata_temp = 0x12345678;
	//	uint16_t d_hworddata_temp = 0x1234;
	WF_DATA_PACK_T tvl_datatemp;
	d_len_temp = WF_NFRAM_DATAST;
	g_wifi_txdecode_buf[0] = WF_FRAME_CODE; //.头码
	g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2]++;
	if (g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2] >= 255)
	{
		g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2] = 0;
	}
	g_wifi_txdecode_buf[3] = g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2]; // 系列号
	g_wifi_txdecode_buf[4] = WF_PROP_VAL;										// 属性
	g_wifi_txdecode_buf[5] = WF_CMD_TYPE_MCUTOCUSTSERV_T2;						// 命令类别
	/*添加唯一码*/
	for (i = 0; i < 8; i++)
	{
		g_wifi_txdecode_buf[WF_NFRAM_DATAST + i] = g_unimac[i];
	}
	/*添加产品类型*/
	g_wifi_txdecode_buf[14] = WF_PROC_COMMERCIALWATERPUR;
	/*添加数据包类型*/
	g_wifi_txdecode_buf[15] = MCUSERVE_MSGTYPE_04APPLET;
	d_len_temp = WF_SERVFRAM_DATAST;
	/*添加TLV数据. CF-PERCEND*/
	tvl_datatemp.data_msgtype = MCUSERVE_04PK_ID_PPLIFE;
	tvl_datatemp.data_len = 2;
	s_txcomdel_u16buf_1.uniByte[0] = 0x00;
	s_txcomdel_u16buf_1.uniByte[1] = g_F1_Percent;
	tvl_datatemp.data_buf = (uint8_t *)(&s_txcomdel_u16buf_1.uniWord);
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;
	/*添加TLV数据. RO-PERCEND*/
	tvl_datatemp.data_msgtype = MCUSERVE_04PK_ID_ROLIFE;
	tvl_datatemp.data_len = 2;
	s_txcomdel_u16buf_1.uniByte[0] = 0x00;
	s_txcomdel_u16buf_1.uniByte[1] = g_F2_Percent;
	tvl_datatemp.data_buf = (uint8_t *)(&s_txcomdel_u16buf_1.uniWord);
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;
	/*添加TLV数据. 净水TDS*/
	tvl_datatemp.data_msgtype = MCUSERVE_04PK_ID_TDSOUT;
	tvl_datatemp.data_len = 2;
	d_hworddata_temp = TDSOUT_Param.TDS_Value;
	//  d_hworddata_temp = 0x10;
	s_txcomdel_u16buf_1.uniByte[0] = (uint8_t)(d_hworddata_temp >> 8);
	s_txcomdel_u16buf_1.uniByte[1] = (uint8_t)(d_hworddata_temp);
	tvl_datatemp.data_buf = (uint8_t *)(&s_txcomdel_u16buf_1.uniWord);
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;
	/*添加TLV数据. 原水TDS*/
	tvl_datatemp.data_msgtype = MCUSERVE_04PK_ID_TDSIN;
	tvl_datatemp.data_len = 2;
	d_hworddata_temp = TDSIN_Param.TDS_Value;
	//	d_hworddata_temp = 0x60;
	s_txcomdel_u16buf_1.uniByte[0] = (uint8_t)(d_hworddata_temp >> 8);
	s_txcomdel_u16buf_1.uniByte[1] = (uint8_t)(d_hworddata_temp);
	tvl_datatemp.data_buf = (uint8_t *)(&s_txcomdel_u16buf_1.uniWord);
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;

	/*添加TLV数据. 原水温度*/
	tvl_datatemp.data_msgtype = MCUSERVE_04PK_ID_WATERINTEMP;
	tvl_datatemp.data_len = 2;
	d_hworddata_temp = TDSIN_Param.Temperature * 10;
	//	d_hworddata_temp = 0xdc;
	s_txcomdel_u16buf_1.uniByte[0] = (uint8_t)(d_hworddata_temp >> 8);
	s_txcomdel_u16buf_1.uniByte[1] = (uint8_t)(d_hworddata_temp);
	tvl_datatemp.data_buf = (uint8_t *)(&s_txcomdel_u16buf_1.uniWord);
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;

	/*添加TLV数据. 日饮用水量*/
	tvl_datatemp.data_msgtype = MCUSERVE_04PK_ID_DRINKVOLDAILY;
	tvl_datatemp.data_len = 2;
	d_worddata_temp = g_F2_Daily_L;
	d_worddata_temp *= g_F2_1000ML_MOD;
	d_worddata_temp /= 10;
	if (d_worddata_temp >= C_FILTER_DAILY_LIMIT)
	{
		d_worddata_temp = C_FILTER_DAILY_LIMIT;
	}
	d_hworddata_temp = (uint16_t)d_worddata_temp;
	s_txcomdel_u16buf_1.uniByte[0] = (uint8_t)(d_hworddata_temp >> 8);
	s_txcomdel_u16buf_1.uniByte[1] = (uint8_t)(d_hworddata_temp);
	tvl_datatemp.data_buf = (uint8_t *)(&s_txcomdel_u16buf_1.uniWord);
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;

	/*添加TLV数据. 总净用量*/
	tvl_datatemp.data_msgtype = MCUSERVE_04PK_ID_PURIFIEDVOLTOTAL;
	tvl_datatemp.data_len = 4;
	d_worddata_temp = g_F2_AllFlow_L;
	d_worddata_temp *= g_F2_1000ML_MOD;
	d_worddata_temp /= 10;
	if (d_worddata_temp >= C_FILTER_ALLMAX_FLOW)
	{
		d_worddata_temp = C_FILTER_ALLMAX_FLOW;
	}
	s_savebottle_cal = d_worddata_temp;
	s_txcomdel_u32buf_1.uniByte[0] = (uint8_t)(d_worddata_temp >> 24);
	s_txcomdel_u32buf_1.uniByte[1] = (uint8_t)(d_worddata_temp >> 16);
	s_txcomdel_u32buf_1.uniByte[2] = (uint8_t)(d_worddata_temp >> 8);
	s_txcomdel_u32buf_1.uniByte[3] = (uint8_t)(d_worddata_temp);
	tvl_datatemp.data_buf = (uint8_t *)(&s_txcomdel_u32buf_1.uniDWord);
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;
	/*添加TLV数据. 日累计用水量*/
	tvl_datatemp.data_msgtype = MCUSERVE_04PK_ID_WATERVOLDAILY;
	tvl_datatemp.data_len = 2;
	d_worddata_temp = g_watervoldaily_L;
	d_worddata_temp *= g_FILTERRAW_MOD;
	d_worddata_temp /= 10;
	d_hworddata_temp = (uint16_t)d_worddata_temp;
	if (d_hworddata_temp >= C_FILTER_DAILY_LIMIT)
	{
		d_hworddata_temp = C_FILTER_DAILY_LIMIT;
	}
	s_txcomdel_u16buf_1.uniByte[0] = (uint8_t)(d_hworddata_temp >> 8);
	s_txcomdel_u16buf_1.uniByte[1] = (uint8_t)(d_hworddata_temp);
	tvl_datatemp.data_buf = (uint8_t *)(&s_txcomdel_u16buf_1.uniWord);
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;

	/*添加TLV数据. 总累计用水量*/
	tvl_datatemp.data_msgtype = MCUSERVE_04PK_ID_WATERVOLTOTAL;
	tvl_datatemp.data_len = 4;
	d_worddata_temp = g_Watervoltotal_L;
	d_worddata_temp *= g_FILTERRAW_MOD;
	d_worddata_temp /= 10;
	if (d_worddata_temp >= C_FILTER_ALLMAX_FLOW)
	{
		d_worddata_temp = C_FILTER_ALLMAX_FLOW;
	}
	s_txcomdel_u32buf_1.uniByte[0] = (uint8_t)(d_worddata_temp >> 24);
	s_txcomdel_u32buf_1.uniByte[1] = (uint8_t)(d_worddata_temp >> 16);
	s_txcomdel_u32buf_1.uniByte[2] = (uint8_t)(d_worddata_temp >> 8);
	s_txcomdel_u32buf_1.uniByte[3] = (uint8_t)(d_worddata_temp);
	tvl_datatemp.data_buf = (uint8_t *)(&s_txcomdel_u32buf_1.uniDWord);
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;

	/*添加TLV数据. 累计制水时间*/
	tvl_datatemp.data_msgtype = MCUSERVE_04PK_ID_PURIFIEDTIMETOTAL;
	tvl_datatemp.data_len = 2;
	s_txcomdel_u16buf_1.uniByte[0] = (uint8_t)(g_purifiedtimetotal_T >> 8);
	s_txcomdel_u16buf_1.uniByte[1] = (uint8_t)(g_purifiedtimetotal_T);
	tvl_datatemp.data_buf = (uint8_t *)(&s_txcomdel_u16buf_1.uniWord);
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;

	/*添加TLV数据. 累计运行时间*/
	tvl_datatemp.data_msgtype = MCUSERVE_04PK_ID_UPTIME;
	tvl_datatemp.data_len = 2;
	s_txcomdel_u16buf_1.uniByte[0] = (uint8_t)(g_uptime_T >> 8);
	s_txcomdel_u16buf_1.uniByte[1] = (uint8_t)(g_uptime_T);
	tvl_datatemp.data_buf = (uint8_t *)(&s_txcomdel_u16buf_1.uniWord);
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;

	/*添加TLV数据. 累计使用次数*/
	tvl_datatemp.data_msgtype = MCUSERVE_04PK_ID_USAGECOUNTTOTAL;
	tvl_datatemp.data_len = 2;
	s_txcomdel_u16buf_1.uniByte[0] = (uint8_t)(g_usagecounttotal >> 8);
	s_txcomdel_u16buf_1.uniByte[1] = (uint8_t)(g_usagecounttotal);
	tvl_datatemp.data_buf = (uint8_t *)(&s_txcomdel_u16buf_1.uniWord);
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;

	/*添加TLV数据. 日累计使用次数*/
	tvl_datatemp.data_msgtype = MCUSERVE_04PK_ID_USAGECOUNTDAILY;
	tvl_datatemp.data_len = 1;
	tvl_datatemp.data_buf = (uint8_t *)(&g_usagecountdaily);
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;
	/*添加TLV数据. 故障*/
	tvl_datatemp.data_msgtype = MCUSERVE_04PK_ID_ERRCODE;
	tvl_datatemp.data_len = WF_ERRCODE_LEN;
	tvl_datatemp.data_buf = (uint8_t *)g_wf_errcode;
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;
	/*添加TVL数据. 节省塑料瓶*/
	tvl_datatemp.data_msgtype = MCUSERVE_04PK_ID_SAVEBOTTLENUM;
	tvl_datatemp.data_len = 4;
	d_worddata_temp = s_savebottle_cal * 2;
	//	d_worddata_temp = g_F2_AllFlow_L;
	//	d_worddata_temp *= g_F2_500ML_MOD;
	//	d_worddata_temp += g_savebottle_rem;
	s_txcomdel_u32buf_1.uniByte[0] = (uint8_t)(d_worddata_temp >> 24);
	s_txcomdel_u32buf_1.uniByte[1] = (uint8_t)(d_worddata_temp >> 16);
	s_txcomdel_u32buf_1.uniByte[2] = (uint8_t)(d_worddata_temp >> 8);
	s_txcomdel_u32buf_1.uniByte[3] = (uint8_t)(d_worddata_temp);
	tvl_datatemp.data_buf = (uint8_t *)(&s_txcomdel_u32buf_1.uniDWord);
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;
	/*添加校验码+尾码*/
	g_wifi_txdecode_buf[1] = (uint8_t)(d_len_temp >> 8);
	g_wifi_txdecode_buf[2] = (uint8_t)(d_len_temp);
	d_chksum_temp = wifi_chcksum_cal(&g_wifi_txdecode_buf[1], d_len_temp - 1);
	g_wifi_txdecode_buf[d_len_temp] = d_chksum_temp;
	d_len_temp += 1;
	g_wifi_txdecode_buf[d_len_temp] = WF_FRAME_CODE;
	d_len_temp += 1;
	// 转码
	g_wifi_com_info.com_tx_length = txdecode_deal_fun(g_wifi_com_info.tx_databuf, g_wifi_txdecode_buf, &d_len_temp);
	canan_senddata_en();
}

/**
 * Function       : canan_mcuserv_05packt_up
 * Description    : MCU -> 业务服务器 -> 商用净水机 -> 05 -> 用户设置参数（即使上报）-> 2B
 * Arguments      : none
 * Return         : none
 */
void canan_mcuserv_05packt_up(void)
{
	uint16_t d_len_temp;
	uint8_t i;
	uint8_t d_chksum_temp;
	WF_DATA_PACK_T tvl_datatemp;
	d_len_temp = WF_NFRAM_DATAST;
	g_wifi_txdecode_buf[0] = WF_FRAME_CODE; //.头码
	g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2]++;
	if (g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2] >= 255)
	{
		g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2] = 0;
	}
	g_wifi_txdecode_buf[3] = g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2]; // 系列号
	g_wifi_txdecode_buf[4] = WF_PROP_VAL;										// 属性
	g_wifi_txdecode_buf[5] = WF_CMD_TYPE_MCUTOCUSTSERV_T2;						// 命令类别
	/*添加唯一码*/
	for (i = 0; i < 8; i++)
	{
		g_wifi_txdecode_buf[WF_NFRAM_DATAST + i] = g_unimac[i];
	}
	/*添加产品类型*/
	g_wifi_txdecode_buf[14] = WF_PROC_COMMERCIALWATERPUR;
	/*添加数据包类型*/
	g_wifi_txdecode_buf[15] = MCUSERVE_MSGTYPE_05USRPARA;
	d_len_temp = WF_SERVFRAM_DATAST;
	/*添加TLV数据,复位开关*/
	tvl_datatemp.data_msgtype = MCUSERVE_05PK_ID_FLITERRST;
	tvl_datatemp.data_len = 1;
	tvl_datatemp.data_buf = (uint8_t *)(&g_wifi_resetcmd);
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;
	/*添加校验码+尾码*/
	g_wifi_txdecode_buf[1] = (uint8_t)(d_len_temp >> 8);
	g_wifi_txdecode_buf[2] = (uint8_t)(d_len_temp);
	d_chksum_temp = wifi_chcksum_cal(&g_wifi_txdecode_buf[1], d_len_temp - 1);
	g_wifi_txdecode_buf[d_len_temp] = d_chksum_temp;
	d_len_temp += 1;
	g_wifi_txdecode_buf[d_len_temp] = WF_FRAME_CODE;
	d_len_temp += 1;
	// 转码
	g_wifi_com_info.com_tx_length = txdecode_deal_fun(g_wifi_com_info.tx_databuf, g_wifi_txdecode_buf, &d_len_temp);
	canan_senddata_en();
}

/**
 * Function       : canan_mcuserv_06packt_up
 * Description    : MCU -> 业务服务器 -> 商用净水机 -> 06 -> 用户操作参数（即使上报）-> 05|0A|0C
 * Arguments      : none
 * Return         : none
 */
void canan_mcuserv_06packt_up(void)
{
	uint16_t d_len_temp;
	uint8_t i;
	uint8_t d_chksum_temp;
	WF_DATA_PACK_T tvl_datatemp;
	d_len_temp = WF_NFRAM_DATAST;
	g_wifi_txdecode_buf[0] = WF_FRAME_CODE; //.头码
	g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2]++;
	if (g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2] >= 255)
	{
		g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2] = 0;
	}
	g_wifi_txdecode_buf[3] = g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2]; // 系列号
	g_wifi_txdecode_buf[4] = WF_PROP_VAL;										// 属性
	g_wifi_txdecode_buf[5] = WF_CMD_TYPE_MCUTOCUSTSERV_T2;						// 命令类别
	/*添加唯一码*/
	for (i = 0; i < 8; i++)
	{
		g_wifi_txdecode_buf[WF_NFRAM_DATAST + i] = g_unimac[i];
	}
	/*添加产品类型*/
	g_wifi_txdecode_buf[14] = WF_PROC_COMMERCIALWATERPUR;
	/*添加数据包类型*/
	g_wifi_txdecode_buf[15] = MCUSERVE_MSGTYPE_06USROPT;
	d_len_temp = WF_SERVFRAM_DATAST;
	if (g_wifi_usr_extfalg.bits.b_06pk_autodisleden)
	{
		/*添加TLV数据,强制冲洗*/
		tvl_datatemp.data_msgtype = MCUSERVE_06PK_ID_STERIGERBTN;
		tvl_datatemp.data_len = 1;
		tvl_datatemp.data_buf = (uint8_t *)(&g_wifi_autodisled);
		canan_TLVdata_add(&tvl_datatemp, d_len_temp);
		d_len_temp += tvl_datatemp.data_len;
		d_len_temp += 2;
		g_wifi_usr_extfalg.bits.b_06pk_autodisleden = 0;
	}
	if (g_wifi_usr_falg.bits.b_06pk_handclren)
	{
		/*添加TLV数据,强制冲洗*/
		tvl_datatemp.data_msgtype = MCUSERVE_06PK_ID_HANDCLR;
		tvl_datatemp.data_len = 1;
		tvl_datatemp.data_buf = (uint8_t *)(&g_wifi_clrsta);
		canan_TLVdata_add(&tvl_datatemp, d_len_temp);
		d_len_temp += tvl_datatemp.data_len;
		d_len_temp += 2;
		g_wifi_usr_falg.bits.b_06pk_handclren = 0;
	}
	if (g_wifi_usr_falg.bits.b_06pk_flgoodswarn)
	{
		/*添加TLV数据,串货报警*/
		tvl_datatemp.data_msgtype = MCUSERVE_06PK_ID_FLGOODSWARN;
		tvl_datatemp.data_len = 1;
		tvl_datatemp.data_buf = (uint8_t *)(&g_wifi_flgoods_warn);
		canan_TLVdata_add(&tvl_datatemp, d_len_temp);
		d_len_temp += tvl_datatemp.data_len;
		d_len_temp += 2;
		g_wifi_usr_falg.bits.b_06pk_flgoodswarn = 0;
	}
	/*添加校验码+尾码*/
	g_wifi_txdecode_buf[1] = (uint8_t)(d_len_temp >> 8);
	g_wifi_txdecode_buf[2] = (uint8_t)(d_len_temp);
	d_chksum_temp = wifi_chcksum_cal(&g_wifi_txdecode_buf[1], d_len_temp - 1);
	g_wifi_txdecode_buf[d_len_temp] = d_chksum_temp;
	d_len_temp += 1;
	g_wifi_txdecode_buf[d_len_temp] = WF_FRAME_CODE;
	d_len_temp += 1;
	// 转码
	g_wifi_com_info.com_tx_length = txdecode_deal_fun(g_wifi_com_info.tx_databuf, g_wifi_txdecode_buf, &d_len_temp);
	canan_senddata_en();
}

/**
 * Function       : canan_mcuserv_err_up
 * Description    : MCU -> 业务服务器 -> 商用净水机 -> 04 -> 小程序设备显示 -> 02 滤芯百分比
 * Arguments      : none
 * Return         : none
 */
void canan_mcuserv_err_up(void)
{
	uint16_t d_len_temp;
	uint8_t i;
	uint8_t d_chksum_temp;
	WF_DATA_PACK_T tvl_datatemp;
	d_len_temp = WF_NFRAM_DATAST;
	g_wifi_txdecode_buf[0] = WF_FRAME_CODE; //.头码
	g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2]++;
	if (g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2] >= 255)
	{
		g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2] = 0;
	}
	g_wifi_txdecode_buf[3] = g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2]; // 系列号
	g_wifi_txdecode_buf[4] = WF_PROP_VAL;										// 属性
	g_wifi_txdecode_buf[5] = WF_CMD_TYPE_MCUTOCUSTSERV_T2;						// 命令类别
	/*添加唯一码*/
	for (i = 0; i < 8; i++)
	{
		g_wifi_txdecode_buf[WF_NFRAM_DATAST + i] = g_unimac[i];
	}
	/*添加产品类型*/
	g_wifi_txdecode_buf[14] = WF_PROC_COMMERCIALWATERPUR;
	/*添加数据包类型*/
	g_wifi_txdecode_buf[15] = MCUSERVE_MSGTYPE_04APPLET;
	d_len_temp = WF_SERVFRAM_DATAST;
	/*添加TLV数据. ERR-CODE*/
	tvl_datatemp.data_msgtype = MCUSERVE_04PK_ID_PPLIFE;
	tvl_datatemp.data_len = 5;
	tvl_datatemp.data_buf = g_wf_errcode;
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;
	/*添加校验码+尾码*/
	g_wifi_txdecode_buf[1] = (uint8_t)(d_len_temp >> 8);
	g_wifi_txdecode_buf[2] = (uint8_t)(d_len_temp);
	d_chksum_temp = wifi_chcksum_cal(&g_wifi_txdecode_buf[1], d_len_temp - 1);
	g_wifi_txdecode_buf[d_len_temp] = d_chksum_temp;
	d_len_temp += 1;
	g_wifi_txdecode_buf[d_len_temp] = WF_FRAME_CODE;
	d_len_temp += 1;
	// 转码
	g_wifi_com_info.com_tx_length = txdecode_deal_fun(g_wifi_com_info.tx_databuf, g_wifi_txdecode_buf, &d_len_temp);
	canan_senddata_en();
}

/**
 * Function       : canan_mcumod_ack
 * Description    : MCU -> 模块 -> ACK -> 0x81
 * Arguments      : none
 * Return         : none
 */
void canan_mcumod_ack(uint8_t ack_index)
{
	uint16_t d_len_temp;
	uint8_t d_chksum_temp;
	d_len_temp = WF_NFRAM_DATAST;
	g_wifi_txdecode_buf[0] = WF_FRAME_CODE;				   //.头码
	g_wifi_txdecode_buf[3] = ack_index;					   // 系列号 第几条信息
	g_wifi_txdecode_buf[4] = WF_CMD_TYPE_MCUTOMODE + 0x80; // 命令类别 //MCU->模块
	/*应答类型*/
	g_wifi_txdecode_buf[5] = WF_ACK_DATAOK; // MCU->模块
	/*添加校验码+尾码*/
	g_wifi_txdecode_buf[1] = (uint8_t)(d_len_temp >> 8);
	g_wifi_txdecode_buf[2] = (uint8_t)(d_len_temp);
	d_chksum_temp = wifi_chcksum_cal(&g_wifi_txdecode_buf[1], d_len_temp - 1);
	g_wifi_txdecode_buf[d_len_temp] = d_chksum_temp;
	d_len_temp += 1;
	g_wifi_txdecode_buf[d_len_temp] = WF_FRAME_CODE;
	d_len_temp += 1;
	// 转码
	g_wifi_com_info.com_tx_length = txdecode_deal_fun(g_wifi_com_info.tx_databuf, g_wifi_txdecode_buf, &d_len_temp);
	canan_senddata_en();
}

/**
 * Function       : canan_mcuserve_ack
 * Description    : MCU -> 业务服务器 -> 商用净水机 -> ACK -> 0x85
 * Arguments      : none
 * Return         : none
 */
void canan_mcuserve_ack(uint8_t ack_index)
{
	uint16_t d_len_temp;
	uint8_t i;
	uint8_t d_chksum_temp;
	d_len_temp = WF_NFRAM_DATAST - 1;
	g_wifi_txdecode_buf[0] = WF_FRAME_CODE;						  //.头码
	g_wifi_txdecode_buf[3] = ack_index;							  // 系列号
	g_wifi_txdecode_buf[4] = WF_PROP_VAL;						  // 属性
	g_wifi_txdecode_buf[5] = WF_CMD_TYPE_MCUTOCUSTSERV_T2 + 0x80; // 命令类别
	/*添加唯一码*/
	for (i = 0; i < 8; i++)
	{
		g_wifi_txdecode_buf[WF_NFRAM_DATAST + i] = g_unimac[i];
	}
	/*添加产品类型*/
	g_wifi_txdecode_buf[13] = WF_PROC_COMMERCIALWATERPUR;
	/*添加数据包类型*/
	g_wifi_txdecode_buf[14] = WF_ACK_DATAOK;
	d_len_temp = WF_SERVFRAM_DATAST - 1;
	/*添加校验码+尾码*/
	g_wifi_txdecode_buf[1] = (uint8_t)(d_len_temp >> 8);
	g_wifi_txdecode_buf[2] = (uint8_t)(d_len_temp);
	d_chksum_temp = wifi_chcksum_cal(&g_wifi_txdecode_buf[1], d_len_temp - 1);
	g_wifi_txdecode_buf[d_len_temp] = d_chksum_temp;
	d_len_temp += 1;
	g_wifi_txdecode_buf[d_len_temp] = WF_FRAME_CODE;
	d_len_temp += 1;
	// 转码
	g_wifi_com_info.com_tx_length = txdecode_deal_fun(g_wifi_com_info.tx_databuf, g_wifi_txdecode_buf, &d_len_temp);
	canan_senddata_en();
}

#if (WIFIRCV_DATATEST_EN)
/**
 * Function       : canan_sendnettime_test
 * Description    : test nettime
 * Arguments      : none
 * Return         : none
 */
void canan_sendnettime_test(void)
{
	uint16_t d_len_temp;
	uint8_t i;
	uint8_t d_chksum_temp;
	WF_DATA_PACK_T tvl_datatemp;
	d_len_temp = WF_NFRAM_DATAST;
	g_wifi_txdecode_buf[0] = WF_FRAME_CODE; //.头码
	g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2]++;
	if (g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2] >= 255)
	{
		g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2] = 0;
	}
	g_wifi_txdecode_buf[3] = g_pack_txindex_arry[WF_CMD_TYPE_MCUTOCUSTSERV_T2]; // 系列号
	g_wifi_txdecode_buf[4] = WF_PROP_VAL;										// 属性
	g_wifi_txdecode_buf[5] = WF_CMD_TYPE_MCUTOCUSTSERV_T2;						// 命令类别
	/*添加唯一码*/
	for (i = 0; i < 8; i++)
	{
		g_wifi_txdecode_buf[WF_NFRAM_DATAST + i] = g_unimac[i];
	}
	/*添加产品类型*/
	g_wifi_txdecode_buf[14] = WF_PROC_COMMERCIALWATERPUR;
	/*添加数据包类型*/
	g_wifi_txdecode_buf[15] = MCUSERVE_MSGTYPE_0BNETTIMESERVE;
	d_len_temp = WF_SERVFRAM_DATAST;
	/*添加TLV数据,复位开关*/
	tvl_datatemp.data_msgtype = 0x01;
	tvl_datatemp.data_len = 6;
	tvl_datatemp.data_buf = (uint8_t *)(g_wf_nettime_info.timedata_buf);
	canan_TLVdata_add(&tvl_datatemp, d_len_temp);
	d_len_temp += tvl_datatemp.data_len;
	d_len_temp += 2;
	/*添加校验码+尾码*/
	g_wifi_txdecode_buf[1] = (uint8_t)(d_len_temp >> 8);
	g_wifi_txdecode_buf[2] = (uint8_t)(d_len_temp);
	d_chksum_temp = wifi_chcksum_cal(&g_wifi_txdecode_buf[1], d_len_temp - 1);
	g_wifi_txdecode_buf[d_len_temp] = d_chksum_temp;
	d_len_temp += 1;
	g_wifi_txdecode_buf[d_len_temp] = WF_FRAME_CODE;
	d_len_temp += 1;
	// 转码
	g_wifi_com_info.com_tx_length = txdecode_deal_fun(g_wifi_com_info.tx_databuf, g_wifi_txdecode_buf, &d_len_temp);
	canan_senddata_en();
}

#endif
/**
 * Function       : txdecode_deal_fun
 * Description    : 转码，0xfe-> 0xfd 0x01; 0xfd-> 0xfd 0x02
 * Arguments      : none
 * Return         : none
 */
uint16_t txdecode_deal_fun(uint8_t *d_dest_buf, uint8_t *d_src_buf, uint16_t *d_lenth)
{
	d_dest_buf[0] = WF_FRAME_CODE;
	s_u16buf_1 = 1;
	for (s_u16buf_2 = 1; s_u16buf_2 < ((*d_lenth) - 1); s_u16buf_2++)
	{
		switch (d_src_buf[s_u16buf_2])
		{
		case WF_FRAMDATA_FD:
			d_dest_buf[s_u16buf_1++] = WF_FRAMDATA_FD;
			d_dest_buf[s_u16buf_1++] = 0x02;
			break;
		case WF_FRAMDATA_FE:
			d_dest_buf[s_u16buf_1++] = WF_FRAMDATA_FD;
			d_dest_buf[s_u16buf_1++] = 0x01;
			break;
		default:
			d_dest_buf[s_u16buf_1++] = d_src_buf[s_u16buf_2];
			break;
		}
	}
	*d_lenth = 0;
	d_dest_buf[s_u16buf_1] = WF_FRAME_CODE;
	return (s_u16buf_1 + 1);
}

/**
 * Function       : rxdecode_deal_fun
 * Description    :
 * Arguments      : none
 * Return         : none
 */
uint16_t rxdecode_deal_fun(uint8_t *d_dest_buf, uint8_t *d_src_buf, uint16_t *d_lenth)
{
	d_dest_buf[0] = WF_FRAME_CODE;
	s_u16buf_1 = 1;
	for (s_u16buf_2 = 1; s_u16buf_2 < ((*d_lenth) - 1); s_u16buf_2++)
	{
		switch (d_src_buf[s_u16buf_2])
		{
		case WF_FRAMDATA_FD:
			if (d_src_buf[s_u16buf_2 + 1] == 0x01)
			{
				d_dest_buf[s_u16buf_1++] = 0xfe;
				s_u16buf_2 += 1;
			}
			else if (d_src_buf[s_u16buf_2 + 1] == 0x02)
			{
				d_dest_buf[s_u16buf_1++] = 0xfd;
				s_u16buf_2 += 1;
			}
			else
			{
				d_dest_buf[s_u16buf_1++] = g_wifi_com_info.rx_databuf[s_u16buf_2];
			}
			break;
		default:
			d_dest_buf[s_u16buf_1++] = g_wifi_com_info.rx_databuf[s_u16buf_2];
			break;
		}
	}
	*d_lenth = 0;
	d_dest_buf[s_u16buf_1] = WF_FRAME_CODE;
	return (s_u16buf_1 + 1);
}

/**
 * Function       : canan_TLVdata_add
 * Description    :
 * Arguments      : none
 * Return         : none
 */
void canan_TLVdata_add(WF_DATA_PACK_T *buf, uint16_t inter_off)
{
	uint8_t i;

	g_wifi_txdecode_buf[inter_off] = buf->data_msgtype;
	if (buf->data_len > 0)
	{ // 有数据
		g_wifi_txdecode_buf[inter_off + 1] = buf->data_len;
		for (i = 2; i < (buf->data_len + 2); i++)
		{
			g_wifi_txdecode_buf[inter_off + i] = *(uint8_t *)(buf->data_buf + i - 2);
		}
	}
}

/**
 * Function       : string_cmp_fun
 * Description    :
 * Arguments      : none
 * Return         : none
 */
uint8_t string_cmp_fun(uint8_t *src, uint8_t *dest, uint8_t len)
{
	uint8_t ret_val = 1, i = 0;
	for (i = 0; i < len; i++)
	{
		if (dest[i] != src[i])
		{
			ret_val = 0;
			break;
		}
	}
	return ret_val;
}

/**
 * Function       : wifi_chcksum_cal
 * Description    :
 * Arguments      : none
 * Return         : none
 */
uint8_t wifi_chcksum_cal(uint8_t *databuf, uint16_t len)
{
	uint8_t d_chcksum = 0;
	uint16_t i;
	for (i = 0; i < len; i++)
	{
		d_chcksum += databuf[i];
	}
	return d_chcksum;
}

/**
 * Function       : canan_senddata_en
 * Description    :
 * Arguments      : none
 * Return         : none
 */
void canan_senddata_en(void)
{
    WIFICOM_TX_IRFLAG_CLR();
    WIFICOM_TX_DATABUF = g_wifi_com_info.tx_databuf[0];
    g_wifi_com_info.comm_tx_cnt = 1;
    WIFICOM_TX_ISR_EN;
}

/**
 * Function       : wifi_tx_isr_callback
 * Description    :
 * Arguments      : none
 * Return         : none
 */
void wifi_tx_isr_callback(void)
{
	if (g_wifi_com_info.comm_tx_cnt < g_wifi_com_info.com_tx_length)
	{
		WIFICOM_TX_DATABUF = g_wifi_com_info.tx_databuf[g_wifi_com_info.comm_tx_cnt];
		g_wifi_com_info.comm_tx_cnt++;
	}
	else
	{
		WIFICOM_TX_ISR_DN;
	}
}

/**
 * Function       : wifi_rx_isr_callback
 * Description    :
 * Arguments      : none
 * Return         : none
 */
void wifi_rx_isr_callback(uint8_t rx_data)
{
	if ((quen_data_info.quen_Tail >= quen_data_info.quen_Head) ||
		((quen_data_info.quen_Tail < quen_data_info.quen_Head) && (quen_data_info.quen_Tail < g_headre_buf[g_quen_dealdata_cnt])))
	{
		ADDQ(rx_data);
	}
	else
	{
		quen_data_info.quen_Tail = quen_data_info.quen_Head;
		g_quen_dealdata_cnt = 0;
		g_quen_databuf_cnt = 0;
		g_headre_buf[g_quen_dealdata_cnt] = quen_data_info.quen_Head;
	}
}
#endif
