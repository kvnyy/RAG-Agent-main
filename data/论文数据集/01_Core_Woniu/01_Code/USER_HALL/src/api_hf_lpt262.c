#include "api_hf_lpt262.h"
#include "api_hf_lpt262_crc32.h"
#include "drv_uart3.h"
#include "bf7807amxx_hal.h"
#include <string.h>
#include <stdio.h>

// UART3 发送缓冲区寄存器
#define WIFICOM_TX_DATABUF          (UART3->BUF)
#define WIFICOM_TX_ISR_EN         SET_BIT(UART3->CON2, UART_CON2_TXIEN)                   // 开启TX发送中断
#define WIFICOM_TX_ISR_DN         CLEAR_BIT(UART3->CON2, UART_CON2_TXIEN)                 // 关闭TX发送中断
#define WIFICOM_TX_IRFLAG_CLR()     SET_BIT(UART3->STATE_CLR, UART_STATE_CLR_TXEMFCL)       // 清除TX空中断标志

typedef struct
{
    char *cmd;
    void (*func)(void *ctx, const char *line, hf_app_ctrl_cb_t ctrl_cb);
} at_cmd_t;

static wifi_ctx_t *s_wifi_ctx = NULL;
// 前置声明各个上报函数（内部调用 send_at_cmd）
static void HF_Report_FilterElement(wifi_ctx_t *ctx, uint8_t id, uint8_t type, uint8_t rst_flag, uint8_t alarm, uint8_t left_per, uint32_t left_time, hf_event_done_cb_t done_cb, void *done_arg);
static void HF_Report_Water(wifi_ctx_t *ctx, uint32_t purify, uint32_t waste, uint32_t total, hf_event_done_cb_t done_cb, void *done_arg);
static void HF_Report_Fault(wifi_ctx_t *ctx, uint8_t code, hf_event_done_cb_t done_cb, void *done_arg);
static void HF_Report_WaterSpeed(wifi_ctx_t *ctx, uint32_t speed, hf_event_done_cb_t done_cb, void *done_arg);
static void HF_Report_OTA(wifi_ctx_t *ctx, hf_ota_action_e action, const char *version, const char *introduction, uint32_t boot_time, uint8_t progress, hf_event_done_cb_t done_cb, void *done_arg);
static void HF_Report_GapTime(wifi_ctx_t *ctx, uint32_t gap_time, hf_event_done_cb_t done_cb, void *done_arg);
static bool pending_enqueue(const char *cmd, uint16_t cmd_len,
                            uint32_t timeout_ms, hf_event_done_cb_t done_cb,
                            void *done_arg, uint32_t tick_now);
/* ================= 环形缓冲区 ================= */
/**
 * @brief 环形缓冲区写入
 *
 * 将一个字节压入WiFi接收环形缓冲区。
 * 缓冲区满时会丢弃最旧的字节并抬高尾指针。
 *
 * @param ctx   WiFi上下文
 * @param byte  待写入字节
 */
static bool ring_push(wifi_ctx_t *ctx, uint8_t byte)
{
    #if 0
    uint16_t next_head = (ctx->rx_head + 1) & HF_RX_RING_MASK; // 位运算代替取模，极快

    // 写入缓冲区
    ctx->rx_ring[ctx->rx_head] = byte;

    if (next_head == ctx->rx_tail)
    {
        // 缓冲区满了！
        // 此时 head 追上了 tail。为了“重头开始/覆盖旧数据”，
        // 我们必须把 tail 也往前推一步，丢弃最老的那个字节。

        ENTER_CRITICAL(); // 关中断保护 tail 指针，防止主循环 Pop 时发生冲突
        ctx->rx_tail = (ctx->rx_tail + 1) & HF_RX_RING_MASK;
        EXIT_CRITICAL(); // 恢复中断状态
    }

    ctx->rx_head = next_head;
    #else
    ctx->rx_ring[ctx->rx_head++] = byte;
    if (ctx->rx_head == HF_RX_RING_SIZE)
    {
        ctx->rx_head = 0;
    }
    #endif
    return true;
}
/**
 * @brief 环形缓冲区读取
 *
 * 从 WiFi 接收环形缓冲区读出一个字节到 byte。
 *
 * @param ctx   WiFi上下文，ring在ctx->rx_ring里
 * @param byte  出参，接收到的字节
 *
 * @return true  - 成功读出
 * @return false - 缓冲区空，读失败
 */
static bool ring_pop(wifi_ctx_t *ctx, uint8_t *byte)
{
    #if 0
    ENTER_CRITICAL();
    if (ctx->rx_head == ctx->rx_tail)
    {
        EXIT_CRITICAL(); // 恢复中断状态
        return false; // 缓冲区空
    }

    *byte = ctx->rx_ring[ctx->rx_tail];
    ctx->rx_tail = (ctx->rx_tail + 1) & HF_RX_RING_MASK;
    EXIT_CRITICAL(); // 恢复中断状态
    #else
    if (ctx->rx_head == ctx->rx_tail)
    {
        return false; // 缓冲区空
    }
    *byte = ctx->rx_ring[ctx->rx_tail++];
    if (ctx->rx_tail == HF_RX_RING_SIZE)
    {
        ctx->rx_tail = 0;
    }
    #endif
    return true;
}

/**
 * @brief 启动 UART 发送（canan_senddata_en）
 *
 * 把 ctx->tx_buf 里 tx_len 字节交给 UART 中断发送。
 * 中断 TX_ISR 会一字节一字节地取出发送。
 *
 * @param ctx        WiFi上下文，底层是 UART / SPI
 *
 * @note  内部不会等待发送完成就返回
 * @warning 调用前要保证 tx_buf 已填好且 tx_busy 非忙
 *          发送由硬件中断驱动，不可重入
 */
static void start_uart_tx(wifi_ctx_t *ctx)
{
    if (ctx->tx_len == 0 || ctx->tx_busy)
        return;

    ctx->tx_index = 1;   // 跳过第0字节，直接进入中断发送
    ctx->tx_busy = true; // 置发送忙，防止AT命令重入

    WIFICOM_TX_IRFLAG_CLR();
    WIFICOM_TX_DATABUF = ctx->tx_buf[0]; // 发送首字节
    WIFICOM_TX_ISR_EN;                   // 开启TX中断
}

/**
 * @brief 发送一条 AT 命令（底层入口）
 *
 * 给 WiFi 模块发 AT 指令。
 * 若 ctx->at_state != IDLE，命令不会发出，
 * 而是挂入 pending_cmd，等上一条命令的 +ok / +ERR 后弹出再发。
 * 该机制保证 AT 指令串行，不会和 OTA GET 与 REPORT 冲突。
 *
 * @param ctx        WiFi上下文，底层是 UART
 * @param cmd        以 '\0' 结尾的 AT 指令，不含 \r\n
 * @param timeout_ms 命令超时毫秒，0 表示默认
 * @param done_cb    完成回调（可为 NULL）
 * @param done_arg   回调参数
 *
 * @note  内部会自动补 \r\n 并开启 TX 中断
 * @note  若 at_state != IDLE，命令会被排队
 *        队列只暂存最后一条，适合 OTA + REPORT 这种模式
 * @note  pending 不支持链式多条挂起
 *
 * @warning 调用前命令字符串必须已经准备好
 *          栈上字符串必须保证在返回前不被释放
 */
static void send_at_cmd(wifi_ctx_t *ctx, const char *cmd, uint32_t timeout_ms, hf_event_done_cb_t done_cb, void *done_arg)
{
    if (ctx->at_state != HF_STATE_IDLE)
    {
        if (s_wifi_ctx && ctx->get_tick_ms)
        {
            pending_enqueue(cmd, (uint16_t)strlen(cmd), timeout_ms, done_cb, done_arg, ctx->get_tick_ms());
        }
        return;
    }
    if (ctx->tx_busy)
    {
        pending_enqueue(cmd, (uint16_t)strlen(cmd), timeout_ms, done_cb, done_arg, ctx->get_tick_ms());
        return;
    }

    uint16_t len = strlen(cmd);
    if (len + 3 > HF_TX_BUF_SIZE)
        return;

    memcpy(ctx->tx_buf, cmd, len);
    ctx->tx_buf[len] = '\r';
    ctx->tx_buf[len + 1] = '\n';
    ctx->tx_buf[len + 2] = 0;
    ctx->tx_len = len + 2;

    start_uart_tx(ctx);

    strncpy(ctx->current_cmd, cmd, HF_HISTORY_LINE_LEN - 1);
    ctx->current_cmd[HF_HISTORY_LINE_LEN - 1] = '\0';
    ctx->cmd_result = HF_CMD_RESULT_NONE;
    //ctx->cmd_retry_count = 0;
    ctx->cmd_done_cb = done_cb;
    ctx->cmd_done_arg = done_arg;

    ctx->at_state = HF_STATE_WAIT_RESP;
    ctx->cmd_start_tick = ctx->get_tick_ms();
    ctx->cmd_timeout_ms = timeout_ms;
}

// ============== Pending 队列 (单文件内实现，资源 ~820B) ==============
static hf_pending_queue_t s_pending_queue;

static bool pending_enqueue(const char *cmd, uint16_t cmd_len,
                            uint32_t timeout_ms, hf_event_done_cb_t done_cb,
                            void *done_arg, uint32_t tick_now)
{
    uint16_t oldest = 0;
    for (uint16_t i = 1; i < HF_PENDING_QUEUE_SIZE; i++)
    {
        if (!s_pending_queue.slots[i].active)
            continue;
        if (!s_pending_queue.slots[oldest].active)
        {
            oldest = i;
            continue;
        }
        if ((int32_t)(s_pending_queue.slots[i].enqueue_tick - s_pending_queue.slots[oldest].enqueue_tick) < 0)
        {
            oldest = i;
        }
    }
    hf_pending_slot_t *s = &s_pending_queue.slots[oldest];
    if (s->active && s_pending_queue.count >= HF_PENDING_QUEUE_SIZE)
    {
        return false;
    }
    if (cmd_len > HF_PENDING_CMD_MAX_LEN - 1)
    {
        cmd_len = HF_PENDING_CMD_MAX_LEN - 1;
    }
    memcpy(s->cmd, cmd, cmd_len);
    s->cmd[cmd_len] = '\0';
    s->cmd_len = cmd_len;
    s->timeout_ms = timeout_ms;
    s->done_cb = done_cb;
    s->done_arg = done_arg;
    s->enqueue_tick = tick_now;
    if (!s->active)
    {
        s->active = true;
        s_pending_queue.count++;
    }
    return true;
}

static bool pending_dequeue_oldest(hf_pending_slot_t *out)
{
    uint16_t oldest = HF_PENDING_QUEUE_SIZE;
    for (uint16_t i = 0; i < HF_PENDING_QUEUE_SIZE; i++)
    {
        if (!s_pending_queue.slots[i].active)
            continue;
        if (oldest >= HF_PENDING_QUEUE_SIZE)
        {
            oldest = i;
            continue;
        }
        if ((int32_t)(s_pending_queue.slots[i].enqueue_tick - s_pending_queue.slots[oldest].enqueue_tick) < 0)
        {
            oldest = i;
        }
    }
    if (oldest >= HF_PENDING_QUEUE_SIZE)
        return false;
    *out = s_pending_queue.slots[oldest];
    memset(&s_pending_queue.slots[oldest], 0, sizeof(hf_pending_slot_t));
    s_pending_queue.count--;
    return true;
}

static void pending_clear(void)
{
    memset(&s_pending_queue, 0, sizeof(s_pending_queue));
}

// ============== 对外暴露 pending 计数 (供调试/诊断) ==============
uint16_t HF_Pending_GetCount(void)
{
    return s_pending_queue.count;
}

// ------- 以下为模块配置命令表 (const) -------
static const char *CFG_CMD_CONFIG =
    "AT+CONFIG={"
    "\"ackey\":\"574726622A35272940444324622E3A4406154219D07B88E6FE2E990912C33F1B5D8AA2877EEB4FD54EAF09A497956BF7\","
    "\"brandEn\":\"Canature\","
    "\"deviceModel\":\"CR-400X2\","
    "\"deviceName\":\"开能牌CR-400X2型反渗透净水机\","
    "\"manufacturerId\":\"fsp\","
    "\"deviceTypeId\":\"02D\","
    "\"prodId\":\"2RTW\","
    "\"productSeries\":\"\","
    "\"manufactureEn\":\"KHong\","
    "\"configName\":\"CN\","
    "\"configType\":\"WSoftener\""
    "}";

static const char *CFG_CMD_SID =
    "AT+SID="
    /* 滤芯1 */
    "filterElement1@filterElement$reset$filterType$alarm$name$id$leftPer,"
    /* 滤芯2 */
    "filterElement2@filterElement$filterType$reset$alarm$name$leftPer$id$leftTime,"
    /* 水温 */
    "rewaterGapTime@cleanTime$day,"
    /* 进水TDS 出水TDS 节约塑料瓶 */
    "water@capacity$purifyWater$wasteWater$totalWater,"
    /* 日累计用水量 */
    "waterSpeed@speed$waterSpeed,"
    /* 故障检测 */
    "commonFaultDetection@fault$code";
// /* 固件校验 */
// "checkSum@checkSum$checkSum,",
// /* 网络信息 */
// "netInfo@netInfo$intensity$BSSID$SSID$IP$RSSI,",
// /* 升级 */
// "update@ota$action$version$introduction$bootTime$progress";

static const char *CFG_CMD_MODE = "AT+MODE=3";
static const char *CFG_CMD_REBOOT = "AT+Z";
static const char *CFG_CMD_RESET = "AT+RESET";
static const char *CFG_CMD_SN = "AT+SN";
static const char *CFG_CMD_STATE = "AT+STATE";
static const char *CFG_CMD_VER = "AT+MCUVER=";
static const char *CFG_CMD_OTAON = "AT+MCUOTA=on,w,600";
static const char *CFG_CMD_WSLQ = "AT+WSLQ"; // 查询信号强度，+ok=Good, 84%
// static const char *CFG_CMD_DESID = "AT+DESID=ALL";
static const char *CFG_CMD_GETOTA = "AT+GETOTADATA=";
static const char *CFG_CMD_WSSID = "AT+WSSSID=CHIPSUN-RD2.4G";
static const char *CFG_CMD_WSKEY = "AT+WSKEY=chipsun@666999";
static const char *CFG_CMD_FACTORY_START = "AT+PRODUCT=1";
static const char *CFG_CMD_FACTORY_DONE = "AT+PRODUCT=0";

// NTP网络校时相关命令
static const char *CFG_CMD_NTP_EN = "AT+NTPEN=on";  // 使能/关闭网络时钟校准
static const char *CFG_CMD_NTP_CHECK = "AT+NTPEN";  // 查询NTP功能当前的启用状态
// static const char *CFG_CMD_NTP_TM = "AT+NTPTM";     // 查询网络时钟
static const char *CFG_CMD_NTP_TM_F = "AT+NTPTM=F"; // 实时校准并获取网络时钟

// 信号强度百分比换算
#if 0
static int wifi_transform_rssi(int rssi_dbm)
{
    int ret;
    ret = (rssi_dbm + 95) * 2;
    if (ret < 70)
    {
        ret = ret - (15 - ret / 5);
    }
    if (ret < 0)
    {
        ret = 0;
    }
    else if (ret > 100)
    {
        ret = 100;
    }
    return ret;
}
#endif

/* ================= 十六进制工具 ================= */
/**
 * @brief 十六进制字符转 4-bit
 *
 * @param c    字符 0-9, A-F, a-f
 * @return     值 0-15
 */
static uint8_t hex_char_to_byte(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    return 0;
}
/**
 * @brief 十六进制字符串转二进制
 *
 * OTA 数据包里的 hex 字符串解析成字节数组。
 * 例如 "e8240020" → {0xE8, 0x24, 0x00, 0x20}
 *
 * @param hex         输入 hex 字符串
 * @param bin         输出 buffer
 * @param max_bin_len 输出 buffer 容量
 * @return            实际转换的字节数
 */
static uint32_t hex_to_bin(const char *hex, uint8_t *bin, uint32_t max_bin_len)
{
    uint32_t hex_len = strlen(hex);
    uint32_t bin_len = hex_len / 2; // 每2字符对应1字节
    if (bin_len > max_bin_len)
    {
        bin_len = max_bin_len; // 限长
    }

    for (uint32_t i = 0; i < bin_len; i++)
    {
        bin[i] = (hex_char_to_byte(hex[i * 2]) << 4) | hex_char_to_byte(hex[i * 2 + 1]);
    }

    return bin_len;
}

/* ================= OTA 状态机 ================= */

/**
 * @brief 计算CRC32校验和
 *
 * @param ctx   WiFi上下文指针
 * @param data  输入数据指针
 * @param len   输入数据长度
 * @return      是否计算完成
 */
static bool ota_crc32_push(wifi_ctx_t *ctx, const uint8_t *data, uint16_t len)
{
    while (len > 0 && ctx->ota.crc32_offset < HF_OTA_CRC_SIZE)
    {
        ctx->ota.crc32_buf[ctx->ota.crc32_offset++] = *data++;
        len--;
    }

    if (ctx->ota.crc32_offset == HF_OTA_CRC_SIZE)
    {
        ctx->ota.expected_crc32 =
            ((uint32_t)ctx->ota.crc32_buf[0]) |
            ((uint32_t)ctx->ota.crc32_buf[1] << 8) |
            ((uint32_t)ctx->ota.crc32_buf[2] << 16) |
            ((uint32_t)ctx->ota.crc32_buf[3] << 24);
        return true;
    }

    return false;
}

/**
 * @brief 重置OTA上下文状态
 *
 * 清空OTA所有状态变量，恢复到初始空闲状态。
 * 通常在OTA完成或失败时调用。
 *
 * @param ctx   WiFi上下文指针
 */
static void ota_reset(wifi_ctx_t *ctx)
{
    ctx->ota.state = HF_OTA_STATE_IDLE; // 空闲状态
    ctx->ota.total_size = 0;            // 固件总长度
    ctx->ota.firmware_size = 0;         // 固件有效长度（去掉末尾4字节CRC）
    ctx->ota.received_size = 0;         // 已经收到的有效字节
    ctx->ota.flash_offset = 0;          // Flash 写指针（字节偏移）
    ctx->ota.expected_crc32 = 0;        // 从 bin 文件最后4字节提取的 CRC32
    ctx->ota.current_packet = 0;        // 当前请求包号
    ctx->ota.page_pos = 0;              // 页缓冲已用字节
    ctx->ota.retry_count = 0;           // 当前包请求失败次数
    ctx->ota.last_send_time = 0;        // 最近一次发 GETOTA 的 tick
    ctx->ota.start_time = 0;            // OTA 总开始 tick

    ctx->ota.crc32_offset = 0;          // CRC32 计算偏移量
    memset(ctx->ota.crc32_buf, 0, sizeof(ctx->ota.crc32_buf));
}

/**
 * @brief 请求下一包 OTA 数据
 *
 * 给模块发 AT+GETOTADATA=N,SIZE，请求第 N 包 SIZE 字节。
 * 模块随后先发 +ok，再发 AT+OTADATA=N,SIZE,HEX_DATA。
 * @param ctx   WiFi 上下文
 * @note  函数内部通过 send_at_cmd 串行
 */
static void ota_send_getdata(wifi_ctx_t *ctx)
{
    char cmd[32];
    snprintf(cmd, sizeof(cmd), "%s%d,%d", CFG_CMD_GETOTA, ctx->ota.current_packet, HF_OTA_PACKET_SIZE);
    send_at_cmd(ctx, cmd, HF_OTA_RETRY_TIMEOUT_MS, NULL, NULL);
    ctx->ota.last_send_time = ctx->get_tick_ms();
}

/**
 * @brief 把页缓冲写入 Flash
 *
 * 当 page_buf 累积 >= 512 字节或者 OTA 结束时，
 * 调用 flash_write_cb 把整页写入芯片 Flash。
 * @param ctx   WiFi 上下文
 */
static void ota_write_page(wifi_ctx_t *ctx)
{
    if (ctx->ota.page_pos > 0 && ctx->ota.flash_write_cb)
    {
        ctx->ota.flash_write_cb(ctx->ota.flash_offset, ctx->ota.page_buf, ctx->ota.page_pos);
        ctx->ota.flash_offset += ctx->ota.page_pos;
    }
    ctx->ota.page_pos = 0;
}

/**
 * @brief OTA 主状态机
 *
 * 被主循环周期性调用，处理 OTA 状态切换。
 * START:    已收到 AT+OTASTART，等模块 AT+GETMCUVER 校验
 * GET_DATA: 下载数据中，parse_line 收包，这里负责超时重试
 * END:      模块发完 AT+OTAEND，写 flash 收尾，通知上层
 * VERIFY:   上层校验 CRC，本函数只回调 HF_OTA_Finish
 *
 * @note OTA 协议时序
 *       1. 模块发 AT+OTASTART=firmware_size
 *       2. MCU 校验 / 擦除
 *       3. 模块发 AT+GETMCUVER -> MCU 回版本号并开启 OTA
 *       4. MCU 发 AT+GETOTADATA=N,SIZE 每包
 *       5. 所有包发完后模块发 AT+OTAEND
 *
 * @note 超时策略
 *       - 单包超时 HF_OTA_RETRY_TIMEOUT_MS（默认3秒），最多 HF_OTA_MAX_RETRY 次
 *       - 总超时 HF_OTA_TOTAL_TIMEOUT_MS（默认5分钟），兜底放弃 OTA
 *
 * @param ctx   WiFi 上下文
 */
static void ota_process(wifi_ctx_t *ctx)
{
    uint32_t now = ctx->get_tick_ms();

    switch (ctx->ota.state)
    {
    case HF_OTA_STATE_START: // 等待 MCU GETMCUVER 进入 GET_DATA
        ctx->ota.state = HF_OTA_STATE_GET_DATA;
        ctx->ota.current_packet = 1;
        ctx->ota.received_size = 0;
        ctx->ota.flash_offset = 0;
        ctx->ota.expected_crc32 = 0;
        ctx->ota.page_pos = 0;
        ctx->ota.retry_count = 0;
        ctx->ota.start_time = ctx->get_tick_ms();
        ctx->ota.last_send_time = 0;

        if (ctx->ota.flash_erase_cb)
        {
            ctx->ota.flash_erase_cb(0, ctx->ota.firmware_size);
        }
        // 这里获取第一包 数据
        ota_send_getdata(ctx);
        break;

    case HF_OTA_STATE_GET_DATA:
    {
        // 总包超时（5分钟）
        if (ctx->ota.start_time > 0 && (now - ctx->ota.start_time) >= HF_OTA_TOTAL_TIMEOUT_MS)
        {
            if (ctx->base->on_ota_fail)
            {
                ctx->base->on_ota_fail(HF_OTA_ERR_TIMEOUT);
            }
            ota_reset(ctx);
            break;
        }

        // 单包超时（3秒），重试或失败
        if (ctx->ota.last_send_time > 0 && (now - ctx->ota.last_send_time) >= HF_OTA_RETRY_TIMEOUT_MS)
        {
            if (ctx->ota.retry_count < HF_OTA_MAX_RETRY)
            {
                ctx->ota.retry_count++;       
                ota_send_getdata(ctx);
            }
            else
            {
                if (ctx->base->on_ota_fail)
                {
                    ctx->base->on_ota_fail(HF_OTA_ERR_MAX_RETRY);
                }
                // OTA失败可以记录一个标志位，后续再判断是否需要重试
                ota_reset(ctx);
            }
            ctx->cmd_retry_count = 0;
        }
        break;
    }

    case HF_OTA_STATE_END:
    {
        if (ctx->ota.page_pos > 0)
        {
            ota_write_page(ctx);
        }

        if (ctx->base->on_ota_end)
        {
            ctx->base->on_ota_end(ctx->ota.firmware_size, ctx->ota.expected_crc32);
        }

        ctx->ota.state = HF_OTA_STATE_VERIFY;
        break;
    }

    case HF_OTA_STATE_VERIFY:
    {
        extern bool hf_ota_verify_firmware(uint32_t bin_len, uint32_t expected_crc32);
        crc32_init();
        if (hf_ota_verify_firmware(ctx->ota.firmware_size, ctx->ota.expected_crc32))
        {
            if (hf_ota_save_flag(ctx->ota.firmware_size, ctx->ota.expected_crc32))
            {
                if (ctx->base->on_ota_progress)
                {
                    ctx->base->on_ota_progress(100);
                }
                // send_at_cmd(ctx, "AT+MCUOTA=on,w", 3000, NULL, NULL); //发送这个容易死
                HAL_Delay(100);
                HAL_NVIC_SystemReset();
            }
            else
            {
                if (ctx->base->on_ota_fail)
                {
                    ctx->base->on_ota_fail(HF_OTA_ERR_CRC);
                }
                ota_reset(ctx);
            }
        }
        else
        {
            if (ctx->base->on_ota_fail)
            {
                ctx->base->on_ota_fail(HF_OTA_ERR_CRC);
            }
            ota_reset(ctx);
        }
        break;
    }

    default:
        break;
    }
}

// RSSI 百分比 -> 枚举
static hf_rssi_e rssi_to_enum(int rssi_percent)
{
    if (rssi_percent >= 80)
    {
        return HF_RSSI_100;
    }
    else if (rssi_percent >= 60)
    {
        return HF_RSSI_80;
    }
    else if (rssi_percent >= 40)
    {
        return HF_RSSI_60;
    }
    else if (rssi_percent >= 20)
    {
        return HF_RSSI_40;
    }
    else
    {
        return HF_RSSI_20;
    }
}

/**
 * @brief 将事件压入 WiFi 上下文的事件队列
 *
 * 将封装好的事件对象拷贝或链接到事件队列尾部，供后续处理任务消费。
 * 该函数通常在中断或底层接收线程中调用。
 *
 * @param ctx    WiFi 上下文指针
 * @param event  待压入的事件对象指针（内容会被复制或引用）
 *
 * @return true  - 压入成功
 * @return false - 队列已满或参数无效
 */
static bool event_push(wifi_ctx_t *ctx, const hf_event_t *event)
{
    uint16_t next = (ctx->event_head + 1) % HF_EVENT_QUEUE_SIZE;
    if (next == ctx->event_tail)
    {
        return false;
    }
    ctx->event_queue[ctx->event_head] = *event;
    ctx->event_head = next;
    return true;
}

/**
 * @brief 从 WiFi 上下文的事件队列中弹出一个事件
 *
 * 从事件队列头部取出一个事件，用于处理任务循环中获取下一个待处理事件。
 *
 * @param ctx    WiFi 上下文指针
 * @param event  输出指针，用于存储弹出的事件内容
 *
 * @return true  - 成功弹出一个事件
 * @return false - 事件队列为空
 */
static bool event_pop(wifi_ctx_t *ctx, hf_event_t *event)
{
    if (ctx->event_head == ctx->event_tail)
    {
        return false;
    }
    *event = ctx->event_queue[ctx->event_tail];
    ctx->event_tail = (ctx->event_tail + 1) % HF_EVENT_QUEUE_SIZE;
    return true;
}

/**
 * @brief 事件主处理循环
 *
 * 依次处理：重启 / 复位 / 水量 / 滤芯 / 故障 / 水速 / OTA 上报。
 * 每个事件都通过 send_at_cmd 发到模块，串行不并发。
 * @param ctx   WiFi 上下文
 */
static void process_event(wifi_ctx_t *ctx)
{
    hf_event_t event;
    if (!event_pop(ctx, &event))
    {
        return;
    }

    switch (event.type)
    {
    case HF_EVENT_REBOOT:
        send_at_cmd(ctx, CFG_CMD_REBOOT, 3000, event.done_cb, event.arg);
        break;

    case HF_EVENT_RESET: // 重置配网，必须在已连接状态
        // if (ctx->proc_step == HF_INIT_END && ctx->wifi_status == HF_SERVER_CONNECT)
        {
            ctx->proc_step = HF_INIT_RESET;
            ctx->wifi_status = HF_WIFI_DISCONNECT;
            if (ctx->base->on_wifi_is_connect)
            {
                ctx->base->on_wifi_is_connect(false);
            }
        }
        break;

    case HF_EVENT_FACTORY: // 厂测模式，必须在OTA空闲状态下设置
        if (ctx->proc_step < HF_INIT_WSSID && ctx->proc_step != HF_OTA_STATE_IDLE)
        {
            ctx->proc_step = HF_INIT_WSSID;
            ctx->wait_timeout_ms = ctx->get_tick_ms();
        }
        break;

    case HF_EVENT_NTP_SYNC: // 查询ntp时间
        send_at_cmd(ctx, CFG_CMD_NTP_TM_F, 1000, event.done_cb, event.arg);
        break;

    case HF_EVENT_GET_STATE:
        send_at_cmd(ctx, CFG_CMD_STATE, 1000, event.done_cb, event.arg);
        break;

    // 上报净水纯水TDS 节约塑料瓶
    case HF_EVENT_REPORT_WATER:
    {
        hf_water_data_t data;
        bool got = false;
        if (ctx->base && ctx->base->report_water_get)
        {
            got = ctx->base->report_water_get(&data);
        }
        if (got)
        {
            HF_Report_Water(ctx, data.purify_water, data.waste_water, data.total_water, event.done_cb, event.arg);
        }
        break;
    }

    // 上报滤芯状态
    case HF_EVENT_REPORT_FILTER_1:
    case HF_EVENT_REPORT_FILTER_2:
    {
        hf_filter_data_t data;
        data.id = event.type == HF_EVENT_REPORT_FILTER_1 ? 1 : 2;
        bool got = false;
        if (ctx->base && ctx->base->report_filter_get)
        {
            got = ctx->base->report_filter_get(&data);
        }
        if (got)
        {
            HF_Report_FilterElement(ctx, event.type == HF_EVENT_REPORT_FILTER_1 ? 1 : 2,
                                    data.filter_type, data.rst_flag, data.alarm, data.left_per, data.left_time, event.done_cb, event.arg);
        }
        break;
    }

    // 上报错误码
    case HF_EVENT_REPORT_FAULT:
    {
        uint8_t code = 0;
        bool got = false;
        if (ctx->base && ctx->base->report_fault_get)
        {
            got = ctx->base->report_fault_get(&code);
        }
        if (got)
        {
            HF_Report_Fault(ctx, code, event.done_cb, event.arg);
        }
        break;
    }

    // 水温
    case HF_EVENT_REPORT_GAPTIME:
    {
        uint32_t gap_time = 0;
        bool got = false;
        if (ctx->base && ctx->base->report_gaptime_get)
        {
            got = ctx->base->report_gaptime_get(&gap_time);
        }
        if (got)
        {
            HF_Report_GapTime(ctx, gap_time, event.done_cb, event.arg);
        }
        break;
    }

    // 日净水量
    case HF_EVENT_REPORT_SPEED: 
    {
        uint32_t speed = 0;
        bool got = false;
        if (ctx->base && ctx->base->report_water_speed_get)
        {
            got = ctx->base->report_water_speed_get(&speed);
        }
        if (got)
        {
            HF_Report_WaterSpeed(ctx, speed, event.done_cb, event.arg);
        }
        break;
    }

    // 上报OTA状态 (目前用不到)
    case HF_EVENT_REPORT_OTA:
    {
        hf_ota_data_t data;
        bool got = false;
        if (ctx->base && ctx->base->report_ota_get)
        {
            got = ctx->base->report_ota_get(&data);
        }
        if (got)
        {
            HF_Report_OTA(ctx, data.action, data.version, data.introduction,
                          data.boot_time, data.progress, event.done_cb, event.arg);
        }
        break;
    }

    default:
        break;
    }
}

/**
 * @brief WiFi 模块重启完成后的回调函数
 *
 * 该函数在发送重启 AT 命令并收到响应后被调用，用于处理重启结果、
 * 更新状态机或执行后续初始化步骤。
 *
 * @param result  AT 命令执行结果（成功、超时、错误等）
 * @param arg     用户自定义参数（通常为 WiFi 上下文指针）
 */
static void hf_reboot_done(hf_cmd_result_e result, void *arg)
{
    wifi_ctx_t *ctx = NULL;
    if (arg == NULL)
    {
        return;
    }

    if (result != HF_CMD_RESULT_OK)
    {
        return;
    }

    ctx = (wifi_ctx_t *)arg;
    ctx->proc_step = HF_INIT_WAIT;
    ctx->wait_timeout_ms = ctx->get_tick_ms();
}

/**
 * @brief 与状态机匹配的 SN（序列号）相关命令完成回调
 *
 * 该函数用于处理获取或设置 SN 的 AT 命令响应，根据执行结果驱动
 * 上层状态机进行下一步操作（如继续发送下一条命令或报错）。
 *
 * @param result  AT 命令执行结果
 * @param arg     用户自定义参数（通常为 WiFi 上下文或命令结构体指针）
 */
static void hf_sn_done_cb(hf_cmd_result_e result, void *arg)
{
    char *p = NULL;
    wifi_ctx_t *ctx = NULL;
    if (arg == NULL)
    {
        return;
    }

    ctx = (wifi_ctx_t *)arg;
    if (ctx->cmd_resp_arg == NULL)
    {
        return;
    }

    // =74E9D842284C
    p = (char *)ctx->cmd_resp_arg;

    // 检测是否存在 ‘=’
    p = strchr(p, '=');
    if (p && strlen(p) >= HF_SN_LEN)
    {
        p++;
        strncpy(ctx->module_attr.sn, p, HF_SN_LEN);
    }

    ctx->proc_step = ctx->next_step; // 等待是否有上报版本事件
}

/**
 * @brief 与状态机匹配的 通用的相关命令完成回调 +ok 或者是 +ERR
 *
 * 该函数用于处理获取或设置通用相关命令 的 AT 命令响应，根据执行结果驱动
 * 上层状态机进行下一步操作（如继续发送下一条命令或报错）。
 *
 * @param result  AT 命令执行结果
 * @param arg     用户自定义参数（通常为 WiFi 上下文或命令结构体指针）
 */
static void hf_common_done_cb(hf_cmd_result_e result, void *arg)
{
    static uint8_t fail_cnt = 0;
    wifi_ctx_t *ctx = NULL;
    if (arg == NULL)
    {
        return;
    }

    ctx = (wifi_ctx_t *)arg;
    if (result != HF_CMD_RESULT_OK) // 增加错误机制, 防止一直失败, 导致状态机卡死
    {
        fail_cnt++;
        if (fail_cnt >= 3)
        {
            fail_cnt = 0;
            ctx->proc_step = HF_INIT_Z;
        }
        return;
    }

    fail_cnt = 0;
    ctx->proc_step = ctx->next_step;
}

/// @brief 查询NTP功能当前的启用状态回调
/// @param result  AT 命令执行结果
/// @param arg     用户自定义参数（通常为 WiFi 上下文或命令结构体指针）
static void hf_ntp_check_done_cb(hf_cmd_result_e result, void *arg)
{
    char *p = NULL;
    wifi_ctx_t *ctx = NULL;
    if (arg == NULL)
    {
        return;
    }

    ctx = (wifi_ctx_t *)arg;
    if (ctx->cmd_resp_arg == NULL)
    {
        return;
    }

    // +ok=on +ok=off
    p = (char *)ctx->cmd_resp_arg;

    // 检测是否存在 ‘on’
    if (strstr(p, "on")) // 已经打开跳转到正常流程
    {
        ctx->proc_step = HF_INIT_SCAN;
    }
    else if (strstr(p, "off"))
    {
        ctx->proc_step = HF_INIT_NTP_EN; // 打开NTP功能
    }
}

/**
 * @brief 开机wifi模块索求版本应答成功的回调
 *
 * 该函数用于处理应答wifi模块在开启OTA功能后，会主动向MCU索求固件版本
 *
 * @param result  AT 命令执行结果
 * @param arg     用户自定义参数（通常为 WiFi 上下文或命令结构体指针）
 */
static void hf_version_done_cb(hf_cmd_result_e result, void *arg)
{
    wifi_ctx_t *ctx = NULL;
    if (arg == NULL)
    {
        return;
    }
    ctx = (wifi_ctx_t *)arg;

    if (ctx->proc_step == HF_INIT_WAIT)
    {
        // 这里不添加arg, 因为要判断应答的数据是不是+ok=on +ok=off
        send_at_cmd(ctx, CFG_CMD_NTP_CHECK, 500, hf_ntp_check_done_cb, ctx);
        ctx->proc_step = HF_INIT_NTP_CHECK; // 查询NTP功能当前的启用状态
        ctx->wait_timeout_ms = ctx->get_tick_ms();
    }
    //else if (ctx->ota.state == HF_OTA_STATE_GET_DATA)
    else if (ctx->proc_step == HF_OTA_STATE_START || ctx->ota.state == HF_OTA_STATE_GET_DATA)
    {
        // 时灵时不灵的。
        //ota_send_getdata(ctx);
    }
}

/**
 * @brief 解析NTP时间响应字符串
 *
 * 响应格式: +ok=2025-3-5 10:10:42 Wed
 *
 * @param response 响应字符串
 * @param time     解析后的时间结构体
 * @return true    解析成功
 * @return false   解析失败
 */
static void hf_ntp_parse_response_cb(hf_cmd_result_e result, void *arg)
{

    hf_ntp_time_t time;
    char *response = NULL;
    wifi_ctx_t *ctx = NULL;
    if (arg == NULL)
    {
        return;
    }

    ctx = (wifi_ctx_t *)arg;
    if (ctx->cmd_resp_arg == NULL)
    {
        return;
    }

    // =2025-3-5 10:10:42 Wed
    response = (char *)ctx->cmd_resp_arg;

    // 查找 "=" 后的时间部分
    const char *p = strchr(response, '=');
    if (!p)
    {
        return;
    }
    p++; // 跳过 "="

    // 格式: YYYY-MM-DD HH:MM:SS Weekday
    int year, month, day, hour, minute, second;
    int parsed = sscanf(p, "%d-%d-%d %d:%d:%d",
                        &year, &month, &day, &hour, &minute, &second);

    if (parsed != 6)
    {
        return;
    }

    // 验证时间范围
    if (year < 2000 || year > 2100 ||
        month < 1 || month > 12 ||
        day < 1 || day > 31 ||
        hour < 0 || hour > 23 ||
        minute < 0 || minute > 59 ||
        second < 0 || second > 59)
    {
        return;
    }

    // 转换为后两位年份存储
    time.year = year % 100;
    time.month = (uint8_t)month;
    time.day = (uint8_t)day;
    time.hour = (uint8_t)hour;
    time.minute = (uint8_t)minute;
    time.second = (uint8_t)second;

    if (ctx->base->on_ntp_time) // 更新到应用层
    {
        ctx->base->on_ntp_time(time.year, time.month, time.day, time.hour, time.minute, time.second);
    }
}

/// @brief 查询wifi模块连接状态回调
/// @param result  AT 命令执行结果
/// @param arg     用户自定义参数（通常为 WiFi 上下文或命令结构体指针）
static void hf_state_done_cb(hf_cmd_result_e result, void *arg)
{
    char *p = NULL;
    wifi_ctx_t *ctx = NULL;
    if (arg == NULL)
    {
        return;
    }

    ctx = (wifi_ctx_t *)arg;
    if (ctx->cmd_resp_arg == NULL)
    {
        return;
    }

    // =SERVER_CONNECT
    p = (char *)ctx->cmd_resp_arg;

    // 检测是否存在 ‘=’
    p = strchr(p, '=');
    if (p)
    {
        p++;
        if (strstr(p, "SERVER_CONNECTING"))
        {
            ctx->wifi_status = HF_WIFI_CONNECTTING;
        }
        else if (strstr(p, "SERVER_CONNECT"))
        {
            ctx->wifi_status = HF_SERVER_CONNECT;
        }
        else
        {
            ctx->wifi_status = HF_WIFI_DISCONNECT;
        }
        if (ctx->base->on_wifi_is_connect)
        {
            ctx->base->on_wifi_is_connect(ctx->wifi_status == HF_SERVER_CONNECT);
        }
    }
}

/**
 * @brief 打开模块的OTA使能回调
 *
 * 该函数用于打开wifi模块的OTA功能
 *
 * @param result  AT 命令执行结果
 * @param arg     用户自定义参数（通常为 WiFi 上下文或命令结构体指针）
 */
// static void hf_otaon_done_cb(hf_cmd_result_e result, void *arg)
// {
//     wifi_ctx_t *ctx = NULL;
//     if (arg == NULL)
//     {
//         return;
//     }
//     ctx = (wifi_ctx_t *)arg;

//     ctx->proc_step = HF_INIT_Z; // 发完复位重启继续等待
// }

/**
 * @brief 查询wifi的连接ap的信号强度
 *
 * @param result  AT 命令执行结果
 * @param arg     用户自定义参数（通常为 WiFi 上下文或命令结构体指针）
 */
static void hf_wslq_done_cb(hf_cmd_result_e result, void *arg)
{
    wifi_ctx_t *ctx = NULL;
    const char *p = NULL;
    int rssi_percent = 0;

    if (arg == NULL)
    {
        return;
    }
    ctx = (wifi_ctx_t *)arg;

    if (result != HF_CMD_RESULT_OK)
    {
        return;
    }

    if (ctx->cmd_resp_arg == NULL)
    {
        return;
    }

    p = (const char *)ctx->cmd_resp_arg;
    if (p == NULL)
    {
        return;
    }

    p = strchr(p, '=');
    if (p)
    {
        p++;

        if (strncmp(p, "Good", 4) == 0)
        {
            p += 5;
        }
        else if (strncmp(p, "Normal", 6) == 0)
        {
            p += 8;
        }
        else if (strncmp(p, "Weak", 4) == 0)
        {
            p += 5;
        }
        else if (strncmp(p, "Disconnected", 12) == 0)
        {
            ctx->module_attr.e_rssi = HF_RSSI_20;
            ctx->module_attr.i_rssi = -100;
            ctx->wifi_status = HF_WIFI_DISCONNECT;
            if (ctx->base->on_wifi_is_connect)
            {
                ctx->base->on_wifi_is_connect(false);
            }
            return;
        }
        else if (strncmp(p, "None", 4) == 0)
        {
            ctx->module_attr.e_rssi = HF_RSSI_20;
            ctx->module_attr.i_rssi = -100;
            return;
        }

        sscanf(p, "%d%%", &rssi_percent);

        ctx->module_attr.e_rssi = rssi_to_enum(rssi_percent);
        ctx->module_attr.i_rssi = (rssi_percent / 2) - 95;
    }
}

/// @brief 写入WIFI SSID回调
/// @param result  AT 命令执行结果
/// @param arg     用户自定义参数（通常为 WiFi 上下文或命令结构体指针）
static void hf_wsssid_done_cb(hf_cmd_result_e result, void *arg)
{
    wifi_ctx_t *ctx = NULL;
    if (arg == NULL)
    {
        return;
    }
    ctx = (wifi_ctx_t *)arg;
    ctx->proc_step = HF_INIT_WSKEY;
}

/// @brief 写入WIFI密码回调
/// @param result  AT 命令执行结果
/// @param arg     用户自定义参数（通常为 WiFi 上下文或命令结构体指针）
static void hf_wskey_done_cb(hf_cmd_result_e result, void *arg)
{
    wifi_ctx_t *ctx = NULL;
    if (arg == NULL)
    {
        return;
    }
    ctx = (wifi_ctx_t *)arg;
    ctx->proc_step = HF_INIT_FACTORY;
}

/**
 * @brief 工厂模式开始回调
 *
 * @param result  AT 命令执行结果
 * @param arg     用户自定义参数（通常为 WiFi 上下文或命令结构体指针）
 */
static void hf_factory_start_cb(hf_cmd_result_e result, void *arg)
{
    wifi_ctx_t *ctx = NULL;
    if (arg == NULL)
    {
        return;
    }
    ctx = (wifi_ctx_t *)arg;
    ctx->proc_step = HF_INIT_FACTORY_WAIT;

    send_at_cmd(ctx, CFG_CMD_REBOOT, 500, NULL, NULL);
}

/**
 * @brief 工厂模式结束回调
 *
 * @param result  AT 命令执行结果
 * @param arg     用户自定义参数（通常为 WiFi 上下文或命令结构体指针）
 */
static void hf_factory_done_cb(hf_cmd_result_e result, void *arg)
{
    wifi_ctx_t *ctx = NULL;
    if (arg == NULL)
    {
        return;
    }
    ctx = (wifi_ctx_t *)arg;
    ctx->proc_step = HF_INIT_Z;  // 厂测失败，返回开机流程
}

/* ================= 初始化配置状态机 ================= */
/*
    流程详述

    MCU ->		"AT+Z"  		 -> WIFI
        <-		"+ok"  			 <-
        ->      "AT+MCUVER=on"   ->
        <-		"+ok"			 <-
        ->		"AT+Z"  		 -> 回到第一步
        <-		"+ok"			 <-
        <-		"AT+GETMCUVER	 <- 
        ->      "AT+MCUVER=XXX"  ->
        <-      "+ok"            <-
        ->      "AT+NTPEN"      ->
        <-		"+ok=on/off"	 <-
        ->      "AT+NTPEN=on"   ->
        <-		"+ok"			 <-
        ->		"AT+Z"  		 -> 回到第一步
        <-		"+ok"			 <-
        ->      "AT+SN"          ->
        <-      "+ok=12345678"   <-
        ->		"AT+CONFIG" 	 ->
        <-      "+ok"		 	 <-   
        ->      "AT+SID"		 ->
        <-      "+ok"			 <-
        ->      "AT+MODE=3"		 ->
        <-		"+ok"			 <-
        ->		"AT+Z"  		 -> 
        <-		"+ok"			 <-

    如果使用 AT+Z 复位模块，模块1.5s内没有返回AT+GETMCUVER，则要主动打开ota功能

        ->      "AT+MCUOTA=on"   ->
        <-		"+ok"  			 <-
        -> 		"AT+Z"			 ->
        <-  	"+ok"  			 <-

        后续的流程与业务一致
*/
static void process_proc_step(wifi_ctx_t *ctx)
{
    if (ctx->at_state != HF_STATE_IDLE)
        return; // 等待上一条命令完成

    switch (ctx->proc_step)
    {               // 按客户提供的2RTW配置指令提供的流程进行
    case HF_INIT_Z: // 复位
        send_at_cmd(ctx, CFG_CMD_REBOOT, 2500, hf_reboot_done, (void *)ctx);
        ctx->next_step = HF_INIT_WAIT;
        ctx->scan_times++;
        if (ctx->scan_times >= 30)
        { // 30次都不行，发重启? 硬件无法控制模块的电源
            ctx->scan_times = 0;
        }
        break;

    case HF_INIT_WAIT: // 等待WIFI主动索求版本号
        if (ctx->get_tick_ms() - ctx->wait_timeout_ms >= 1500)
        {
            ctx->proc_step = HF_INIT_OTAON; // 去使能
        }
        break;

    case HF_INIT_OTAON: // 打开MCUOTA的使能
        ctx->next_step = HF_INIT_Z;
        send_at_cmd(ctx, CFG_CMD_OTAON, 500, hf_common_done_cb, (void *)ctx);
        break;

    case HF_INIT_NTP_CHECK: // 查询NTP功能当前的启用状态
        if (ctx->get_tick_ms() - ctx->wait_timeout_ms >= 1500)
        {
            ctx->proc_step = HF_INIT_Z;
        }
        break;

    case HF_INIT_NTP_EN: // 打开NTP功能
        ctx->next_step = HF_INIT_Z;
        send_at_cmd(ctx, CFG_CMD_NTP_EN, 500, hf_common_done_cb, (void *)ctx);
        break;

    case HF_INIT_SCAN: // 扫描阶段， 一直循环扫描是否存在AT设备
        ctx->next_step = HF_INIT_CONFIG;
        send_at_cmd(ctx, CFG_CMD_SN, 1500, hf_sn_done_cb, (void *)ctx);
        break;

    case HF_INIT_CONFIG: // 默认开机进行初始化模组
        ctx->next_step = HF_INIT_SID;
        send_at_cmd(ctx, CFG_CMD_CONFIG, 1500, hf_common_done_cb, (void *)ctx);
        break;

    case HF_INIT_SID:   // 写入物模型
        ctx->next_step = HF_INIT_MODE;
        send_at_cmd(ctx, CFG_CMD_SID, 1500, hf_common_done_cb, (void *)ctx);
        break;

    case HF_INIT_MODE:  // 启用SoftAP配网
        ctx->next_step = HF_INIT_REBOOT;
        send_at_cmd(ctx, CFG_CMD_MODE, 1500, hf_common_done_cb, (void *)ctx);
        break;

    case HF_INIT_REBOOT: // 重启
        ctx->next_step = HF_INIT_END;
        send_at_cmd(ctx, CFG_CMD_REBOOT, 500, hf_common_done_cb, (void *)ctx);
        break;

    case HF_INIT_RESET: // 重置解绑，仅测试的时候需要这个状态
        ctx->next_step = HF_INIT_CONFIG;
        send_at_cmd(ctx, CFG_CMD_RESET, 500, hf_common_done_cb, (void *)ctx);
        break;

    case HF_INIT_END:  // 服务器已连接     
        break;       

    case HF_INIT_WSSID:  // 写入WIFI SSID
        send_at_cmd(ctx, CFG_CMD_WSSID, 1500, hf_wsssid_done_cb, (void *)ctx);
        break;

    case HF_INIT_WSKEY:  // 写入WIFI密码
        send_at_cmd(ctx, CFG_CMD_WSKEY, 1500, hf_wskey_done_cb, (void *)ctx);
        break;

    case HF_INIT_FACTORY:  // 启动厂测模式
        send_at_cmd(ctx, CFG_CMD_FACTORY_START, 1500, hf_factory_start_cb, (void *)ctx);
        break;

    case HF_INIT_FACTORY_WAIT: // 等待厂测模式结束
        if (ctx->get_tick_ms() - ctx->wait_timeout_ms >= HF_FACTORY_TIMEOUT_MS)
        {
            // 超时了，说明厂测失败, 
            ctx->proc_step = HF_INIT_FACTORY_DONE;
        }
        break;

    case HF_INIT_FACTORY_DONE:         // 厂测模式结束
        if (ctx->wait_timeout_ms > 0)  // 未被清0 说明厂测失败
        {
            send_at_cmd(ctx, CFG_CMD_FACTORY_DONE, 3000, hf_factory_done_cb, NULL);
        }
        ctx->base->on_factory_done(ctx->wait_timeout_ms > 0 ? 1 : 0);
        break;

    default:
        break;
    }
}

/**
 * @brief 历史消息入栈
 *
 * 该函数用于将wifi上报的消息按行存储
 *
 * @param ctx
 * @param line     用户自定义参数（通常为 WiFi 上下文或命令结构体指针）
 */
static void history_push(wifi_ctx_t *ctx, const char *line)
{

#if HISTORY_LINE_DEBUG == 1
    uint16_t len = strlen(line);
    if (len >= HF_HISTORY_LINE_LEN)
    {
        len = HF_HISTORY_LINE_LEN - 1;
    }
    strncpy(ctx->history[ctx->history_index], line, len);
    ctx->history[ctx->history_index][len] = '\0';

    ctx->history_index = (ctx->history_index + 1) % HF_HISTORY_MAX_LINES;
    if (ctx->history_count < HF_HISTORY_MAX_LINES)
    {
        ctx->history_count++;
    }
#endif
}

/* ==================== AT 指令处理器表 ==================== */
/**
 * @brief 处理模块+ok通知 (+OK)
 *
 * @param ctx      WiFi上下文指针
 * @param line     完整的命令行
 * @param ctrl_cb  应用层控制回调
 */
static void at_cmd_handle_ok(void *ctx, const char *line, hf_app_ctrl_cb_t ctrl_cb)
{
    wifi_ctx_t *wifi = (wifi_ctx_t *)ctx;
    if (wifi == NULL || line == NULL)
    {
        return;
    }

    // 只有在等待响应状态下才处理+ok
    if (wifi->at_state != HF_STATE_WAIT_RESP)
    {
        return;
    }
    // +ok= 后面的内容作为参数传递
    char *p = (char *)line + 3;

    // 收到就更新应答结果
    wifi->cmd_result = HF_CMD_RESULT_OK;
    wifi->at_state = HF_STATE_IDLE;
    if (wifi->cmd_done_cb)
    {
        #if 0
        // 直接在 buf 里补做 +ok=74E9D842284C，不新分配
        if (wifi->cmd_done_arg == NULL)
        {
            // 提取+ok= 后面的内容作为参数 从‘=’后面开始
            wifi->cmd_done_arg = (void *)p;
            wifi->cmd_done_cb(wifi->cmd_result, (void *)wifi);
        }
        else
        {
            wifi->cmd_done_cb(wifi->cmd_result, wifi->cmd_done_arg);
        }
        #else
        wifi->cmd_resp_arg = (void *)p;
        wifi->cmd_done_cb(wifi->cmd_result, (void *)wifi);
        #endif
        // 要及时释放参数
        wifi->cmd_done_arg = NULL;
        wifi->cmd_resp_arg = NULL;
    }
}

/**
 * @brief 处理模块错误通知 (+ERR)
 *
 * @param ctx      WiFi上下文指针
 * @param line     完整的命令行
 * @param ctrl_cb  应用层控制回调
 */
static void at_cmd_handle_err(void *ctx, const char *line, hf_app_ctrl_cb_t ctrl_cb)
{
    wifi_ctx_t *wifi = (wifi_ctx_t *)ctx;
    if (wifi == NULL || line == NULL)
    {
        return;
    }

    // 只有在等待响应状态下才处理+ERR
    if (wifi->at_state != HF_STATE_WAIT_RESP)
    {
        return;
    }

    // 提取+ERR= 后面的内容作为参数传递
    char *p = (char *)line + 4;
    // 收到就更新应答结果
    wifi->cmd_result = HF_CMD_RESULT_ERR;
    wifi->at_state = HF_STATE_IDLE;
    // 解析错误码
    p = strstr(p, "-");
    if (p != NULL)
    {
        p++;
        wifi->cmd_err = (hf_cmd_err_e)(*p - '0');
    }

    //最后再次回调一下
    if (wifi->cmd_done_cb)
    {
        wifi->cmd_done_cb(wifi->cmd_result, (void *)wifi);
    }
}

/**
 * @brief 处理模块状态变化通知 (+STATE=xxx)
 *
 * @param ctx      WiFi上下文指针
 * @param line     完整的命令行
 * @param ctrl_cb  应用层控制回调
 */
static void at_cmd_handle_state(void *ctx, const char *line, hf_app_ctrl_cb_t ctrl_cb)
{
    wifi_ctx_t *wifi = (wifi_ctx_t *)ctx;
    if (wifi == NULL || line == NULL)
    {
        return;
    }
    if (strstr(line, "SERVER_CONNECTTING"))
    {
    }
    else if (strstr(line, "SERVER_CONNECT"))
    {
        wifi->wifi_status = HF_SERVER_CONNECT;
        if (wifi->base->on_wifi_is_connect)
        {
            wifi->base->on_wifi_is_connect(true);
        }
        wifi->delay_report_inc_ms = 0;
    }
    else if (strstr(line, "WIFI_CONNECTTING"))
    {

    }
    else if (strstr(line, "WIFI_CONNECT"))
    {
        wifi->wifi_status = HF_WIFI_CONNECT;
        if (wifi->proc_step == HF_INIT_FACTORY_WAIT)
        {
            // 厂测模式下，WIFI_CONNECT 通知说明厂测成功
            wifi->proc_step = HF_INIT_FACTORY_DONE;
            wifi->wait_timeout_ms = 0;
        }
    }
    // 广播配网超时10分钟
    else if (strstr(line, "SMARTLINK_TIMEOUT"))
    {
        wifi->proc_step = HF_INIT_Z;
    }  
    else if (strstr(line, "SERVER_DISCONNECT"))
    {
        wifi->wifi_status = HF_WIFI_DISCONNECT;
        if (wifi->base->on_wifi_is_connect)
        {
            wifi->base->on_wifi_is_connect(false);
        }
    }
    else if (strstr(line, "DISCONNECT"))
    {
        wifi->wifi_status = HF_WIFI_DISCONNECT;
        if (wifi->base->on_wifi_is_connect)
        {
            wifi->base->on_wifi_is_connect(false);
        }
    }
}

/**
 * @brief 应答云端putchar指令
 *
 * @param ctx      WiFi上下文指针
 * @param line     完整的命令行
 * @param ctrl_cb  应用层控制回调
 */
static void hf_send_putchar_ack(wifi_ctx_t *ctx, const char *service, bool success, hf_putchar_err_e err)
{
    char ack_buf[128];
    if (success)
    {
        snprintf(ack_buf, sizeof(ack_buf), "AT+REPORT=%s,{\"success\":1}", service);
    }
    else
    {
        snprintf(ack_buf, sizeof(ack_buf), "AT+REPORT=%s,{\"success\":0,\"err\":%d}", service, (int)err);
    }
    send_at_cmd(ctx, ack_buf, 1500, NULL, NULL);
}

/**
 * @brief 处理云端下发的控制指令 (+PUTCHAR=service,{json})
 *
 * 协议栈解析后调用应用层的 ctrl_cb(返回 bool 表示执行成功与否)，
 * 然后主动回一条 AT+REPORT=<service>,{"success":...} 给模组，由模组代发服务器。
 *
 * @param ctx      WiFi上下文指针
 * @param line     完整的命令行
 * @param ctrl_cb  应用层控制回调（返回 true 成功 false 失败/未知）
 */
static void at_cmd_handle_putchar(void *ctx, const char *line, hf_app_ctrl_cb_t ctrl_cb)
{
    wifi_ctx_t *wifi = (wifi_ctx_t *)ctx;
    if (!wifi || !ctrl_cb)
        return;

    const char *data = line + 9;
    const char *comma = strchr(data, ',');
    if (!comma)
    {
        hf_send_putchar_ack(wifi, "unknown", false, HF_PUTCHAR_ERR_JSON);
        return;
    }

    char service[32] = {0};
    int slen = comma - data;
    if (slen > 31)
        slen = 31;
    strncpy(service, data, slen);
    service[slen] = '\0';

    bool ok = ctrl_cb(service, comma + 1);
    // 回复云端, 如果开启了AT+SETUP, 就要回复ok
    // hf_send_putchar_ack(wifi, service, ok, ok ? HF_PUTCHAR_ERR_OK : HF_PUTCHAR_ERR_UNKNOWN);
}

/**
 * @brief 处理模组版本请求 (AT+GETMCUVER)
 *
 * 两种场景需要响应：
 * 1. 开机初始化阶段
 * 2. OTA过程中模组重启后重新请求
 *
 * @param ctx      WiFi上下文指针
 * @param line     完整的命令行
 * @param ctrl_cb  应用层控制回调
 */
static void at_cmd_handle_getmcuver(void *ctx, const char *line, hf_app_ctrl_cb_t ctrl_cb)
{
    wifi_ctx_t *wifi = (wifi_ctx_t *)ctx;
    if (wifi == NULL || line == NULL)
    {
        return;
    }

    char version[24];
    sprintf(version, "%s", CFG_CMD_VER);
    strcat(version, CUSTOM_SOFT_VERSION);
    wifi->cmd_result = HF_CMD_RESULT_OK;
    wifi->at_state = HF_STATE_IDLE;

    // OTA 场景：
    if (wifi->ota.state != HF_OTA_STATE_IDLE)
    {
        // 模块发送OTASTART指令后，需要等待模组重启，再回复版本号
        // 此处时灵时不灵的
        if (wifi->ota.state == HF_OTA_STATE_START || wifi->ota.state == HF_OTA_STATE_GET_DATA)
        {
            // wifi->ota.state = HF_OTA_STATE_GET_DATA;
            wifi->ota.state = HF_OTA_STATE_START;   // 重第一包开启
            wifi->ota.current_packet = 1;
            wifi->ota.received_size = 0;
            wifi->ota.flash_offset = 0;
            wifi->ota.expected_crc32 = 0;
            wifi->ota.page_pos = 0;
            wifi->ota.retry_count = 0;
            wifi->ota.start_time = wifi->get_tick_ms();

            // if (wifi->ota.flash_erase_cb) 
            // {
            //     wifi->ota.flash_erase_cb(0, wifi->ota.firmware_size);
            // }
        }
    }
    else
    {
        // send_at_cmd(wifi, version, 500, hf_version_done_cb, (void *)wifi);
    }

    // 回 MCU 自己的版本号给模块
    send_at_cmd(wifi, version, 500, hf_version_done_cb, (void *)wifi);
}

/**
 * @brief 处理OTA升级开始指令 (AT+OTASTART=firmware_size)
 *
 * 模组发送此命令后会重启，MCU需要保存固件长度并等待模组重启。
 *
 * @param ctx      WiFi上下文指针
 * @param line     完整的命令行
 * @param ctrl_cb  应用层控制回调
 */
static void at_cmd_handle_otastart(void *ctx, const char *line, hf_app_ctrl_cb_t ctrl_cb)
{
    wifi_ctx_t *wifi = (wifi_ctx_t *)ctx;
    if (wifi == NULL || line == NULL)
    {
        return;
    }

    char version[24];
    uint32_t firmware_size = 0;
    sscanf(line + 12, "%u", &firmware_size);

    // if (firmware_size > 0 && firmware_size <= HF_OTA_PACKET_MAX_SIZE)
    if (firmware_size > HF_OTA_CRC_SIZE && firmware_size <= HF_OTA_PACKET_MAX_SIZE)
    
    {
        wifi->ota.total_size = firmware_size;
        wifi->ota.firmware_size = firmware_size - HF_OTA_CRC_SIZE;
        wifi->ota.total_packet = wifi->ota.total_size / HF_OTA_PACKET_SIZE;
        if (wifi->ota.total_size % HF_OTA_PACKET_SIZE)
        {
            wifi->ota.total_packet += 1;
        }
        wifi->ota.state = HF_OTA_STATE_START;
        wifi->wifi_status = HF_WIFI_DISCONNECT;

        wifi->at_state = HF_STATE_IDLE;
        sprintf(version, "%s", CFG_CMD_VER);
        strcat(version, CUSTOM_SOFT_VERSION);
        send_at_cmd(wifi, version, 1500, NULL, NULL);
    }
}

/**
 * @brief 处理OTA升级结束指令 (AT+OTAEND)
 *
 * 模组发送此命令表示OTA数据传输完成，MCU需要完成剩余数据写入和CRC校验。
 *
 * @param ctx      WiFi上下文指针
 * @param line     完整的命令行
 * @param ctrl_cb  应用层控制回调
 */
static void at_cmd_handle_otaend(void *ctx, const char *line, hf_app_ctrl_cb_t ctrl_cb)
{
    wifi_ctx_t *wifi = (wifi_ctx_t *)ctx;
    if (wifi == NULL || line == NULL)
    {
        return;
    }
    wifi->ota.state = HF_OTA_STATE_END;
}

/**
 * @brief 处理OTA数据回复 (AT+OTADATA=N,SIZE,HEX_DATA)
 *
 * 模组回复格式：AT+OTADATA=N,SIZE,HEX_DATA
 * N: 包号，SIZE: 声明的数据大小(字节)，HEX_DATA: 十六进制格式的数据
 *
 * @param ctx      WiFi上下文指针
 * @param line     完整的命令行
 * @param ctrl_cb  应用层控制回调
 */
static void at_cmd_handle_otadata(void *ctx, const char *line, hf_app_ctrl_cb_t ctrl_cb)
{
    wifi_ctx_t *wifi = (wifi_ctx_t *)ctx;
    if (wifi == NULL || line == NULL)
    {
        return;
    }

    if (wifi->ota.state != HF_OTA_STATE_GET_DATA)
        return;

    wifi->at_state = HF_STATE_IDLE;

    const char *data_part = line + 11;
    const char *comma1 = strchr(data_part, ',');
    if (!comma1)
        return;

    const char *comma2 = strchr(comma1 + 1, ',');
    if (!comma2)
        return;

    uint16_t packet_idx = 0;
    uint16_t declared_len = 0;

    sscanf(data_part, "%hu,", &packet_idx);    // 包号
    sscanf(comma1 + 1, "%hu,", &declared_len); // 声明的二进制长度
    const char *hex_data = comma2 + 1;         // Hex 数据段

    // 包号匹配
    if (packet_idx != wifi->ota.current_packet)
    {
        return; // 序号不匹配，可能是重传或乱序，丢弃并继续等待正确序号
    }

    //有的时候会混入这个命令，要重置ota
    if (strstr(hex_data, "GETMCUVER"))
    {
        char version[24];
        sprintf(version, "%s", CFG_CMD_VER);
        strcat(version, CUSTOM_SOFT_VERSION);
        wifi->cmd_result = HF_CMD_RESULT_OK;
        wifi->at_state = HF_STATE_IDLE;
        wifi->ota.state = HF_OTA_STATE_START;
        wifi->ota.current_packet = 1;
        wifi->ota.received_size = 0;
        wifi->ota.flash_offset = 0;
        wifi->ota.expected_crc32 = 0;
        wifi->ota.page_pos = 0;
        wifi->ota.retry_count = 0;
        wifi->ota.start_time = wifi->get_tick_ms();
        send_at_cmd(wifi, version, 500, NULL, NULL);
        return;
    }
    
    // 校验 Hex 长度奇偶
    uint32_t hex_len = strlen(hex_data);
    if (hex_len % 2 != 0)
    {    
        ota_send_getdata(wifi); // 立即重发第 N 包，不等 3 秒
        return;
    }

    uint16_t bin_len = hex_len / 2;
    if (bin_len != declared_len || declared_len == 0 || declared_len > HF_OTA_PACKET_SIZE)
    {
        ota_send_getdata(wifi); // 立即重发第 N 包
        return;
    }

    uint8_t bin_buf[HF_OTA_PACKET_SIZE];
    if (!hex_to_bin(hex_data, bin_buf, bin_len))
    {
        ota_send_getdata(wifi);
        return;
    }

    #if 0
    // 截断到有效长度，bin 尾部 CRC 区不写入 Flash
    uint32_t effective_size = wifi->ota.total_size - HF_OTA_CRC_SIZE;
    uint32_t remaining = effective_size - wifi->ota.received_size;
    if (remaining == 0)
    {
        return;
    }

    // 剩余写空间 = effective - received；超过部分就是 CRC，不写 flash
    uint16_t write_len = (bin_len < remaining) ? bin_len : remaining;

    // bin_len > remaining 时，尾部 4 字节就是 CRC32
    if (bin_len > remaining)
    {
        uint16_t crc_offset = remaining;
        uint8_t crc_len = bin_len - remaining;
        if (crc_len > HF_OTA_CRC_SIZE)
            crc_len = HF_OTA_CRC_SIZE;

        wifi->ota.expected_crc32 = 0;
        wifi->ota.crc32_offset = 0;
        for (uint8_t i = 0; i < crc_len; i++)
        {
            wifi->ota.expected_crc32 |= ((uint32_t)bin_buf[crc_offset + i] << (wifi->ota.crc32_offset * 8));
            wifi->ota.crc32_offset++;
        }
    }
    #else
    uint32_t effective_size = wifi->ota.firmware_size;
    uint32_t remaining = effective_size - wifi->ota.received_size;
    uint16_t write_len = 0;

    if (remaining > 0)
    {
        write_len = (bin_len < remaining) ? bin_len : (uint16_t)remaining;
    }

    /* bin_buf[0..write_len-1] 是固件正文，后面的字节属于 CRC32。
    * 这样最后 4 字节 CRC 单独成包时，write_len 为 0，也能正常收 CRC。
    */
    if (bin_len > write_len)
    {
        ota_crc32_push(wifi, bin_buf + write_len, bin_len - write_len);
    }
    #endif

    // 写入 flash（分页）
    uint16_t src_offset = 0;
    uint16_t len_to_write = write_len;
    while (len_to_write > 0)
    {
        uint16_t free_space = HF_OTA_FLASH_PAGE_SIZE - wifi->ota.page_pos;
        if (free_space == 0)
        {
            // 满页写 Flash
            if (wifi->ota.flash_write_cb)
            {
                wifi->ota.flash_write_cb(wifi->ota.flash_offset,
                                         wifi->ota.page_buf,
                                         HF_OTA_FLASH_PAGE_SIZE);
            }
            wifi->ota.flash_offset += HF_OTA_FLASH_PAGE_SIZE;
            wifi->ota.page_pos = 0;
            free_space = HF_OTA_FLASH_PAGE_SIZE;
        }

        uint16_t copy_len = (len_to_write < free_space) ? len_to_write : free_space;
        memcpy(wifi->ota.page_buf + wifi->ota.page_pos, bin_buf + src_offset, copy_len);
        wifi->ota.page_pos += copy_len;
        src_offset += copy_len;
        len_to_write -= copy_len;
    }

    // 推进 received_size，跳过 CRC
    wifi->ota.received_size += write_len;
    // 此时 received_size 不含 CRC，只代表有效固件字节

    // 有效固件全收齐后，剩余 4 字节 CRC 不需写 flash
    #if 0
    if (wifi->ota.received_size >= effective_size)
    {
        if (wifi->ota.page_pos > 0)
        {
            if (wifi->ota.flash_write_cb)
            {
                wifi->ota.flash_write_cb(wifi->ota.flash_offset,
                                         wifi->ota.page_buf,
                                         wifi->ota.page_pos);
            }
            wifi->ota.flash_offset += wifi->ota.page_pos;
            wifi->ota.page_pos = 0;
        }

        // 最后进入 END，校验 CRC 并通知上层
        // 注意最后 4 字节已被提取到 expected_crc32
        wifi->ota.state = HF_OTA_STATE_END;
        // 校验在主循环 ota_process 里完成...
    }
    #else
    if (wifi->ota.received_size >= effective_size)
    {
        if (wifi->ota.crc32_offset < HF_OTA_CRC_SIZE)
        {
            wifi->ota.current_packet++;
            wifi->ota.retry_count = 0;
            ota_send_getdata(wifi);
            return;
        }

        if (wifi->ota.page_pos > 0)
        {
            if (wifi->ota.flash_write_cb)
            {
                wifi->ota.flash_write_cb(wifi->ota.flash_offset,
                                        wifi->ota.page_buf,
                                        wifi->ota.page_pos);
            }
            wifi->ota.flash_offset += wifi->ota.page_pos;
            wifi->ota.page_pos = 0;
        }

        wifi->ota.state = HF_OTA_STATE_END;
    }
    #endif

    // 进度上报：模块在线时每次收到一包都上报
    uint8_t progress = 0;
    if (wifi->ota.total_size > 0)
    {
        progress = (wifi->ota.received_size * 100) / wifi->ota.total_size;
    }
    if (wifi->base->on_ota_progress)
    {
        wifi->base->on_ota_progress(progress);
    }

    // 请求下一包
    if (wifi->ota.received_size < effective_size)
    {
        wifi->ota.current_packet++;
        wifi->ota.retry_count = 0;
        ota_send_getdata(wifi);
    }
}

/* ==================== AT 指令解析表 ==================== */
static at_cmd_t at_cmd_table[] = {
    {"+STATE=", at_cmd_handle_state},
    {"+PUTCHAR=", at_cmd_handle_putchar},
    {"AT+GETMCUVER", at_cmd_handle_getmcuver},
    {"AT+OTASTART=", at_cmd_handle_otastart},
    {"AT+OTAEND", at_cmd_handle_otaend},
    {"AT+OTADATA=", at_cmd_handle_otadata},
    {"+ok", at_cmd_handle_ok},
    {"+ERR", at_cmd_handle_err},
};

/* ================= 非请求 URC 解析 ================= */
/**
 * @brief 解析模块发来的整行内容
 *
 * WiFi 模块每收到 \r\n 就会把 line 传进来。
 * 分三步：先看有没有业务指令，再判断 +ok / +ERR，都不是丢掉。
 *
 * @param ctx      WiFi 上下文
 * @param line     一整行字符串（不含 \r\n）
 * @param ctrl_cb  业务回调（PUTCHAR 用）
 */
static void parse_line(wifi_ctx_t *ctx, const char *line, hf_app_ctrl_cb_t ctrl_cb)
{
    // 历史记录里先记下来
    history_push(ctx, line);

    // 1. 先匹配 AT 指令表（业务主动上报）
    for (uint8_t i = 0; i < sizeof(at_cmd_table) / sizeof(at_cmd_table[0]); i++)
    {
        if (at_cmd_table[i].func && strncmp(line, at_cmd_table[i].cmd, strlen(at_cmd_table[i].cmd)) == 0)
        {
            at_cmd_table[i].func((void *)ctx, line, ctrl_cb);
            ctx->cmd_retry_count = 0;
            return;
        }
    }
}

/*  ======================================================================== */
/* ==================== 对外 API / 初始化 ==================== */
/*  ======================================================================== */

/**
 * @brief 初始化 HF 协议
 *
 * 清空上下文，注册系统 tick / 业务回调表。
 * ctx 必须是静态或全局，函数内不会再 malloc。
 *
 * @param ctx       WiFi 上下文（调用者提供，清零后初始化）
 * @param get_tick  获取系统 tick 的函数指针
 * @param base      业务回调表（可选）
 */
void hf_protocol_stack_init(wifi_ctx_t *ctx, uint32_t (*get_tick)(void), hf_vtable_t *base)
{
    memset(ctx, 0, sizeof(wifi_ctx_t));
    ctx->get_tick_ms = get_tick;
    ctx->at_state = HF_STATE_IDLE;
    ctx->proc_step = HF_INIT_Z;
    ctx->scan_times = 0;
    ctx->rx_head = 0;
    ctx->rx_tail = 0;
    ctx->base = base;
    memset(ctx->rx_ring, 0, HF_RX_RING_SIZE);
    memset(ctx->line_buf, 0, HF_LINE_MAX_LEN);
#if HISTORY_LINE_DEBUG == 1
    ctx->history_index = 0;
    ctx->history_count = 0;
#endif

    s_pending_queue.count = 0;
    for (int i = 0; i < HF_PENDING_QUEUE_SIZE; i++)
    {
        memset(&s_pending_queue.slots[i], 0, sizeof(hf_pending_slot_t));
    }

    s_wifi_ctx = ctx;
}

/**
 * @brief 接收中断处理函数
 *
 * 当UART或其他物理接口接收到一个字节时，应在中断上下文中调用此函数。
 * 该函数会将字节压入接收环形缓冲区，并尝试解析完整的AT响应行。
 *
 * @param ctx   WiFi上下文指针
 * @param byte  接收到的字节数据
 */
void hf_protocol_rx_irq(wifi_ctx_t *ctx, uint8_t byte)
{
    if (ctx == NULL && s_wifi_ctx != NULL)
    {
        ring_push(s_wifi_ctx, byte);
    }
    else
    {
        ring_push(ctx, byte);
    }
}

/**
 * @brief 发送中断处理函数
 *
 * 当底层硬件准备好发送下一个字节时调用。该函数从发送环形缓冲区
 * 取出数据并交给硬件发送，直到缓冲区为空或硬件繁忙。
 *
 * @param ctx   WiFi上下文指针
 */
void hf_protocol_tx_irq(wifi_ctx_t *ctx)
{
    if (ctx == NULL && s_wifi_ctx)
    {
        if (s_wifi_ctx->tx_index < s_wifi_ctx->tx_len)

        {
            // 发送字节偏移
            WIFICOM_TX_DATABUF = s_wifi_ctx->tx_buf[s_wifi_ctx->tx_index];
            s_wifi_ctx->tx_index++;
        }
        else
        {
            WIFICOM_TX_ISR_DN; // 发送完成，关闭TX中断
            s_wifi_ctx->tx_busy = false;
        }
    }
    else
    {
        if (ctx->tx_index < ctx->tx_len)
        {
            // 发送字节偏移
            WIFICOM_TX_DATABUF = ctx->tx_buf[ctx->tx_index++];
        }
        else
        {
            WIFICOM_TX_ISR_DN; // 发送完成，关闭TX中断
            ctx->tx_busy = false;
        }
    }
}

/**
 * @brief 协议栈主处理任务（非阻塞）10ms
 *
 * 应在主循环或独立任务中周期性调用。负责处理事件队列、检查命令超时、
 * 重试失败命令等。每次调用处理一个待处理事件或执行一次超时检测。
 *
 * @param ctx       WiFi上下文指针
 * @param ctrl_cb   应用层控制回调，用于状态机事件通知
 */
void hf_protocol_stack_entry(wifi_ctx_t *ctx, hf_app_ctrl_cb_t ctrl_cb)
{
    uint8_t byte;

    // 1. 从 Ring Buffer 读取数据，按 \r 或 \n 切割行
    while (ring_pop(ctx, &byte))
    {
        // 按行分割
        if (byte == '\r' || byte == '\n')
        {
            if (ctx->line_pos > 0)
            {
                ctx->line_buf[ctx->line_pos] = '\0';
                parse_line(ctx, ctx->line_buf, ctrl_cb);
                ctx->line_pos = 0;
            }
        }
        else
        {
            // 未识别到换行符，继续累加
            if (ctx->line_pos < HF_LINE_MAX_LEN - 1)
            {
                ctx->line_buf[ctx->line_pos++] = byte;
            }
        }
    }

    // 2. 超时检测 (防止模组死机导致状态机卡死)
    if (ctx->at_state == HF_STATE_WAIT_RESP)
    {
        if ((ctx->get_tick_ms() - ctx->cmd_start_tick) >= ctx->cmd_timeout_ms)
        {
            ctx->cmd_result = HF_CMD_RESULT_TIMEOUT;
            ctx->at_state = HF_STATE_IDLE;
            ctx->cmd_retry_count++;
            if (ctx->cmd_retry_count >= 3) // 设备可能脱离总线, 或者死机了
            {
                ctx->cmd_retry_count = 0;
                ctx->proc_step = HF_INIT_Z;
                ctx->wifi_status = HF_WIFI_DISCONNECT;
                if (ctx->base->on_wifi_is_connect)
                {
                    ctx->base->on_wifi_is_connect(false);
                }
            } 
        }
    }

    // 3. 自动执行初始化配置流程,!! 流程执行完 才能有上报的一些动作存在
    if (ctx->proc_step < HF_INIT_MAX)
    {
        process_proc_step(ctx);
    }

    // 4. 处理外部事件队列 (初始化完成后才能处理)
    if (ctx->proc_step >= HF_INIT_END && ctx->at_state == HF_STATE_IDLE)
    {
        process_event(ctx);
    }

    // 4.5 OTA 状态机
    if (ctx->ota.state != HF_OTA_STATE_IDLE && ctx->ota.state != HF_OTA_STATE_FLASH)
    {
        ota_process(ctx);
    }

    // 4.6 Pending 补发：外设空闲时把挂起的命令发出去
    if (s_pending_queue.count > 0 && ctx->at_state == HF_STATE_IDLE && !ctx->tx_busy)
    {
        hf_pending_slot_t p;
        if (pending_dequeue_oldest(&p))
        {
            send_at_cmd(ctx, p.cmd, p.timeout_ms, p.done_cb, p.done_arg);
        }
    }

    // 5. 定时上报数据 (初始化完成且连云成功后，通过事件队列推送)
    if (ctx->proc_step >= HF_INIT_END && ctx->proc_step < HF_INIT_WSSID)
    {
        // 假设是10ms进来一次, 延迟2S后等连接稳定再上报
        ctx->delay_report_inc_ms++;
        if (ctx->delay_report_inc_ms < 300)
        {
            return;
        }
        ctx->delay_report_inc_ms = 300;

        uint32_t now = ctx->get_tick_ms();
        if (((now - ctx->last_wslq_tick) >= HF_AP_SCAN_TIMES) &&
            ctx->at_state == HF_STATE_IDLE &&
            ctx->ota.state == HF_OTA_STATE_IDLE)
        {
            ctx->last_wslq_tick = now;
            send_at_cmd(ctx, CFG_CMD_WSLQ, 3000, hf_wslq_done_cb, (void *)ctx);

            hf_event_t evt = {
                .type = HF_EVENT_GET_STATE,
                .data_cb = NULL,
                .done_cb = hf_state_done_cb,
                .arg = (void *)ctx,
            };
            hf_evt_push(ctx, &evt);
            // +ok=SERVER_CONNECT
        }

        static uint32_t s_last_report_tick = 0;

        // 5. 定时轮询上报数据 (每5分钟，仅在未OTA且已连云时执行)
        // 上报时机：距离上次已满5分钟 且 AT总线空闲 且 OTA未进行
        if (((now - s_last_report_tick) >= 300000UL || s_last_report_tick == 0) && // 5分钟 = 300000ms
            ctx->at_state == HF_STATE_IDLE &&
            ctx->ota.state == HF_OTA_STATE_IDLE && 
            ctx->wifi_status == HF_SERVER_CONNECT)
        {

            s_last_report_tick = now;

            // 一次轮询按序上报所有数据类型，事件入队后由HF_Protocol_Task异步消费，不阻塞主循环
            hf_event_t ev_list[] = {
                {HF_EVENT_REPORT_WATER, 0},
                {HF_EVENT_REPORT_FILTER_1, 0},
                {HF_EVENT_REPORT_FILTER_2, 0},
                {HF_EVENT_REPORT_FAULT, 0},
                {HF_EVENT_REPORT_GAPTIME, 0},
                {HF_EVENT_REPORT_SPEED, 0},
            };
            uint8_t ev_count = sizeof(ev_list) / sizeof(ev_list[0]);
            // uint8_t pushed = 0;
            for (uint8_t i = 0; i < ev_count; i++)
            {
                if (hf_evt_push(ctx, &ev_list[i]))
                {
                    // pushed++;
                }
                else
                {
                    // 事件队列满时放弃本次轮询（下次5分钟再试），避免重复上报
                    break;
                }
            }

            // 10分钟同步一次， 这里5分进来一次
            if (ctx->ntp_last_sync_tick == 0 || ctx->ntp_last_sync_tick >= 2)
            {
                ctx->ntp_last_sync_tick = 0;
                hf_event_t ev_list = {
                    .type = HF_EVENT_NTP_SYNC,
                    .done_cb = hf_ntp_parse_response_cb,
                    .arg = (void *)ctx,
                };
                hf_evt_push(ctx, &ev_list); // 发送ntp同步事件
            }
            else
            {
                ctx->ntp_last_sync_tick++;
            }
        }
    }
}

/*  ======================================================================== */
/* ===================== 外部API：数据上报接口 ============================= */
/*  ======================== 由应用层主动调= =============================== */
/*  ======================================================================== */

// 上报用临时发送缓冲区（注意不能在中断 / 多线程同时调用，WiFi只有一个调用者 OK）
static char g_report_buf[160];

/**
 * @brief 上报水量数据（纯净水、废水、总水量）
 *
 * 应用层调用此函数向WiFi模块发送水量上报命令。
 * 该函数为异步操作，结果通过done_cb回调通知。
 *
 * @param ctx        WiFi上下文指针
 * @param purify     纯净水累计流量（单位：升或自定义）
 * @param waste      废水累计流量
 * @param total      总进水流量
 * @param done_cb    命令发送完成后的回调（可选）
 * @param done_arg   回调参数
 */
void HF_Report_Water(wifi_ctx_t *ctx, uint32_t purify, uint32_t waste, uint32_t total, hf_event_done_cb_t done_cb, void *done_arg)
{
    if (ctx->wifi_status != HF_SERVER_CONNECT)
        return;

    int len = snprintf(g_report_buf, sizeof(g_report_buf),
                       "AT+REPORT=water,{\"purifyWater\":%u,\"wasteWater\":%u,\"totalWater\":%u}",
                       purify, waste, total);
    send_at_cmd(ctx, g_report_buf, 3000, done_cb, done_arg);
}

/**
 * @brief 上报滤芯状态
 *
 * @param ctx       WiFi上下文指针
 * @param id        滤芯ID（0~N）
 * @param type      滤芯类型（PP棉、活性炭、RO膜等）
 * @param rst_flag  复位标志（0：未复位，1：已复位）
 * @param alarm     告警标志（0：正常，1：需更换）
 * @param left_per  剩余寿命百分比（0~100）
 * @param left_time 剩余寿命时间（单位：秒）
 * @param done_cb   完成回调
 * @param done_arg  回调参数
 */
void HF_Report_FilterElement(wifi_ctx_t *ctx, uint8_t id, uint8_t type, uint8_t rst_flag, uint8_t alarm, uint8_t left_per, uint32_t left_time, hf_event_done_cb_t done_cb, void *done_arg)
{
    if (ctx->wifi_status != HF_SERVER_CONNECT)
        return;
    #if 0
    char name[24] = {0};
    sprintf(name, "滤芯%d", id);
    if (id == 1)
    {
        snprintf(g_report_buf, sizeof(g_report_buf),
                 "AT+REPORT=filterElement%d,{\"filterType\":%d,\"reset\":%d,\"alarm\":%d,\"name\":\"%s\",\"id\":%d,\"leftPer\":%d}",
                 id, type, rst_flag, alarm, name, id, left_per);
    }
    else if (id == 2)
    {
        snprintf(g_report_buf, sizeof(g_report_buf),
                 "AT+REPORT=filterElement%d,{\"filterType\":%d,\"reset\":%d,\"alarm\":%d,\"name\":\"%s\",\"id\":%d,\"leftPer\":%d,\"leftTime\":%d}",
                 id, type, rst_flag, alarm, name, id, left_per, left_time);
    }
    #else
    snprintf(g_report_buf, sizeof(g_report_buf), "AT+REPORT=filterElement%d,{\"alarm\":%d,\"leftPer\":%d}", id, alarm, left_per);
#endif
    send_at_cmd(ctx, g_report_buf, 3000, done_cb, done_arg);
}

/**
 * @brief 上报故障码
 *  应用层调用此函数向WiFi模块发送故障码上报命令。
 * 该函数为异步操作，结果通过done_cb回调通知。
 * @param ctx       WiFi上下文指针
 * @param code      故障码（0~255）
 * @param done_cb   完成回调
 * @param done_arg  回调参数
 */
void HF_Report_Fault(wifi_ctx_t *ctx, uint8_t code, hf_event_done_cb_t done_cb, void *done_arg)
{
    if (ctx->wifi_status != HF_SERVER_CONNECT)
        return;
    int len = snprintf(g_report_buf, sizeof(g_report_buf),
                       "AT+REPORT=commonFaultDetection,{\"code\":%d}", code);
    send_at_cmd(ctx, g_report_buf, 3000, done_cb, done_arg);
}

/**
 * @brief 上报水速
 *  应用层调用此函数向WiFi模块发送水速上报命令。
 * 该函数为异步操作，结果通过done_cb回调通知。
 * @param ctx       WiFi上下文指针
 * @param speed     水速（单位：m/s）
 * @param done_cb   完成回调
 * @param done_arg  回调参数
 */
void HF_Report_WaterSpeed(wifi_ctx_t *ctx, uint32_t speed, hf_event_done_cb_t done_cb, void *done_arg)
{
    if (ctx->wifi_status != HF_SERVER_CONNECT)
        return;

    int len = snprintf(g_report_buf, sizeof(g_report_buf),
                       "AT+REPORT=waterSpeed,{\"waterSpeed\":%d}", speed);
    send_at_cmd(ctx, g_report_buf, 2000, done_cb, done_arg);
}

/**
 * @brief 上报水温
 *  应用层调用此函数向WiFi模块发送水温上报命令。
 * 该函数为异步操作，结果通过done_cb回调通知。
 * @param ctx       WiFi上下文指针
 * @param gap_time 水温（单位：℃）
 * @param done_cb     完成回调
 * @param done_arg    回调参数
 */
void HF_Report_GapTime(wifi_ctx_t *ctx, uint32_t gap_time, hf_event_done_cb_t done_cb, void *done_arg)
{
    if (ctx->wifi_status != HF_SERVER_CONNECT)
        return;

    int len = snprintf(g_report_buf, sizeof(g_report_buf),
                       "AT+REPORT=rewaterGapTime,{\"day\":%d}", gap_time);
    send_at_cmd(ctx, g_report_buf, 2000, done_cb, done_arg);
}

/*  ======================================================================== */
/* ===================== 对外 API：事件队列 ============================= */
/*  ======================================================================== */

/**
 * @brief 将外部事件压入协议栈事件队列
 *
 * 可用于应用层主动注入事件（如按键、传感器中断），
 * 使协议栈统一处理。
 *
 * @param ctx    WiFi上下文指针
 * @param event  事件对象（内容会被复制到内部队列）
 * @return true  压入成功；false 队列满或参数无效
 */
bool hf_evt_push(wifi_ctx_t *ctx, const hf_event_t *event)
{
    return event_push(ctx, event);
}

/**
 * @brief 获取当前事件队列中待处理的事件数量
 *
 * @param ctx   WiFi上下文指针
 * @return      队列中事件个数
 */
uint16_t HF_Event_GetCount(wifi_ctx_t *ctx)
{
    uint16_t count = (ctx->event_head - ctx->event_tail + HF_EVENT_QUEUE_SIZE) % HF_EVENT_QUEUE_SIZE;
    return count;
}

/**
 * @brief 清空事件队列
 *
 * 用于在需要时（如OTA升级完成）清空事件队列，
 * 避免事件积压导致的内存泄漏。
 *
 * @param ctx   WiFi上下文指针
 */
void HF_Event_Clear(wifi_ctx_t *ctx)
{
    memset(ctx->event_queue, 0, sizeof(ctx->event_queue));
    ctx->event_head = 0;
    ctx->event_tail = 0;
}

/*  ======================================================================== */
/*  ====================== 外部API：数据回调注册接口 ========================= */
/*  ======================================================================== */

/**
 * @brief 注册水位上报完成后的应用层回调
 *
 * 当HF_Report_Water执行完毕（收到WiFi模块确认或超时），
 * 会调用此注册的回调函数。
 *
 * @param ctx   WiFi上下文指针
 * @param cb    回调函数指针（可为NULL，表示不处理）
 */
void HF_Register_ReportWaterCB(wifi_ctx_t *ctx, hf_report_water_cb_t cb)
{
    //ctx->report_water_cb = cb;
}

/**
 * @brief 注册滤芯上报完成回调
 * @param ctx   WiFi上下文指针
 * @param cb    回调函数
 */
void HF_Register_ReportFilterCB(wifi_ctx_t *ctx, hf_report_filter_cb_t cb)
{
   // ctx->report_filter_cb = cb;
}

/**
 * @brief 注册故障上报完成回调
 * @param ctx   WiFi上下文指针
 * @param cb    回调函数
 */
void HF_Register_ReportFaultCB(wifi_ctx_t *ctx, hf_report_fault_cb_t cb)
{
    //ctx->report_fault_cb = cb;
}

/**
 * @brief 注册水流速度上报完成回调
 * @param ctx   WiFi上下文指针
 * @param cb    回调函数
 */
void HF_Register_ReportWaterSpeed(wifi_ctx_t *ctx, hf_report_water_speed_cb_t cb)
{
    //ctx->report_water_speed_cb = cb;
}

/**
 * @brief 注册OTA状态上报完成回调
 * @param ctx   WiFi上下文指针
 * @param cb    回调函数
 */
void HF_Register_ReportOTA(wifi_ctx_t *ctx, hf_report_ota_cb_t cb)
{
    //ctx->report_ota_cb = cb;
}

/*  ======================================================================== */
/*  ===================== 外部API：数据上报接口  ============================= */
/*  ======================================================================== */

/**
 * @brief 上报OTA状态信息
 *
 * @param ctx           WiFi上下文指针
 * @param action        升级动作（0-检查新版本，1-启动升级）
 * @param version       当前版本号
 * @param introduction  版本描述信息
 * @param boot_time     升级完成时间（秒）
 * @param progress      升级进度（0-100）
 * @param done_cb       完成回调
 * @param done_arg      回调参数
 */
void HF_Report_OTA(wifi_ctx_t *ctx, hf_ota_action_e action, const char *version,
                   const char *introduction, uint32_t boot_time, uint8_t progress,
                   hf_event_done_cb_t done_cb, void *done_arg)
{
    if (ctx->wifi_status != HF_SERVER_CONNECT)
        return;

    int len = snprintf(g_report_buf, sizeof(g_report_buf),
                       "AT+REPORT=update,{\"action\":%d,\"version\":\"%s\",\"introduction\":\"%s\",\"bootTime\":%u,\"progress\":%u}",
                       action, version, introduction, boot_time, progress);
    send_at_cmd(ctx, g_report_buf, 3000, done_cb, done_arg);
}

/*  ======================================================================== */
/* ===================== 外部API：命令执行结果查询 ========================= */
/*  ======================================================================== */
/*  ======================================================================== */

/**
 * @brief 获取最近一次AT命令的执行结果
 *
 * 通常用于在完成回调中判断命令是否成功。
 *
 * @param ctx   WiFi上下文指针
 * @return      命令结果枚举（成功、超时、错误等）
 */
hf_cmd_result_e HF_Cmd_GetResult(wifi_ctx_t *ctx)
{
    return ctx->cmd_result;
}

/**
 * @brief 获取当前正在执行的AT命令字符串
 *
 * 用于调试或超时后重试。
 *
 * @param ctx   WiFi上下文指针
 * @return      指向命令字符串的指针，若无命令则返回NULL
 */
const char *HF_Cmd_GetCurrent(wifi_ctx_t *ctx)
{
    return ctx->current_cmd;
}

/*  ======================================================================== */
/* ===================== 外部API：OTA接口 ============================= */
/*  ======================================================================== */

/**
 * @brief OTA完成处理
 *
 * OTA数据接收完成后，应用层调用此函数通知WiFi模块。
 * 如果成功，发送AT+MCUOTA=on,w,600命令，并保存升级标志到Flash。
 *
 * @param ctx      WiFi上下文指针
 * @param success  OTA是否成功
 */
void HF_OTA_Finish(wifi_ctx_t *ctx, bool success)
{
    if (success)
    {
        extern bool hf_ota_verify_firmware(uint32_t bin_len, uint32_t expected_crc32);
        extern bool hf_ota_save_flag(uint32_t bin_len, uint32_t crc32);

        if (!hf_ota_verify_firmware(ctx->ota.firmware_size, ctx->ota.expected_crc32))
        {
            if (ctx->base->on_ota_fail)
            {
                ctx->base->on_ota_fail(HF_OTA_ERR_CRC);
            }
            ota_reset(ctx);
            return;
        }

        bool flag_ok = hf_ota_save_flag(ctx->ota.firmware_size, ctx->ota.expected_crc32);

        if (flag_ok && ctx->base->on_ota_progress)
        {
            ctx->base->on_ota_progress(100);
        }

        send_at_cmd(ctx, "AT+MCUOTA=on,w,600", 3000, NULL, NULL);
        HAL_Delay(500);
        HAL_NVIC_SystemReset();
    }
    ota_reset(ctx);
}

/**
 * @brief 获取OTA已接收数据大小
 *
 * @param ctx   WiFi上下文指针
 * @return      已接收字节数
 */
uint32_t HF_OTA_GetReceivedSize(wifi_ctx_t *ctx)
{
    return ctx->ota.received_size;
}

/**
 * @brief 获取OTA固件总大小
 *
 * @param ctx   WiFi上下文指针
 * @return      固件总字节数
 */
uint32_t HF_OTA_GetTotalSize(wifi_ctx_t *ctx)
{
    return ctx->ota.total_size;
}

// 其他 Report 注册 / 查询 API ...
