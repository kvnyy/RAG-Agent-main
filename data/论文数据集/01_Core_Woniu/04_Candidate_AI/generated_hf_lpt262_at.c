#include "generated_hf_lpt262_at.h"

#include <string.h>

typedef enum
{
    CMD_KIND_RAW = 0,
    CMD_KIND_INIT_Z,
    CMD_KIND_MCUVER,
    CMD_KIND_OTA_ON,
    CMD_KIND_CONFIG,
    CMD_KIND_SID,
    CMD_KIND_MODE,
    CMD_KIND_REPORT,
    CMD_KIND_RESET,
    CMD_KIND_GET_OTA_DATA,
    CMD_KIND_OTA_COMMIT,
} CmdKind_t;

typedef enum
{
    INIT_STEP_START = 0,
    INIT_STEP_WAIT_MCUVER,
    INIT_STEP_OTA_ON,
    INIT_STEP_CONFIG,
    INIT_STEP_SID,
    INIT_STEP_MODE,
    INIT_STEP_REBOOT,
    INIT_STEP_DONE,
} InitStep_t;

typedef struct
{
    char cmd[WONIU_AT_CMD_MAX];
    uint16_t timeout_ms;
    uint8_t retry_max;
    CmdKind_t kind;
} CmdEntry_t;

typedef struct
{
    uint8_t rx_ring[WONIU_AT_RX_RING_SIZE];
    uint16_t rx_head;
    uint16_t rx_tail;

    char line[WONIU_AT_LINE_MAX];
    uint16_t line_pos;
    uint8_t line_overflow;

    CmdEntry_t queue[WONIU_AT_CMD_QUEUE_SIZE];
    uint8_t q_head;
    uint8_t q_tail;
    uint8_t q_count;

    char active_cmd[WONIU_AT_CMD_MAX];
    uint16_t active_len;
    uint16_t tx_pos;
    uint16_t timeout_ms;
    uint32_t start_ms;
    uint8_t retry_left;
    uint8_t tx_busy;
    uint8_t waiting_resp;
    CmdKind_t active_kind;

    InitStep_t init_step;
    uint32_t init_wait_ms;
    uint8_t version_seen;
    uint8_t cloud_connected;
    WoniuAtResult_t last_result;

    WoniuAtOtaState_t ota_state;
    uint32_t ota_total;
    uint32_t ota_received;
    uint16_t ota_seq;
    uint8_t ota_packet[WONIU_AT_OTA_PACKET_MAX];

    WoniuAtPort_t port;
    WoniuAtCallbacks_t cb;
    WoniuAtOtaPort_t ota;
} WoniuAtContext_t;

static WoniuAtContext_t s_at;

static const char k_cmd_config[] =
    "AT+CONFIG={"
    "\"ackey\":\"574726622A35272940444324622E3A4406154219D07B88E6FE2E990912C33F1B5D8AA2877EEB4FD54EAF09A497956BF7\","
    "\"brandEn\":\"Canature\","
    "\"deviceModel\":\"CR-400X2\","
    "\"deviceName\":\"Canature CR-400X2 RO Water Purifier\","
    "\"manufacturerId\":\"fsp\","
    "\"deviceTypeId\":\"02D\","
    "\"prodId\":\"2RTW\","
    "\"productSeries\":\"\","
    "\"manufactureEn\":\"KHong\","
    "\"configName\":\"CN\","
    "\"configType\":\"WSoftener\""
    "}";

static const char k_cmd_sid[] =
    "AT+SID="
    "filterElement1@filterElement$reset$filterType$alarm$name$id$leftPer,"
    "filterElement2@filterElement$filterType$reset$alarm$name$leftPer$id$leftTime,"
    "rewaterGapTime@cleanTime$day,"
    "water@capacity$purifyWater$wasteWater$totalWater,"
    "waterSpeed@speed$waterSpeed,"
    "commonFaultDetection@fault$code";

static uint32_t now_ms(void)
{
    if (s_at.port.now_ms != 0)
    {
        return s_at.port.now_ms();
    }
    return 0u;
}

static uint8_t str_eq_prefix(const char *s, const char *prefix)
{
    while (*prefix != '\0')
    {
        if (*s != *prefix)
        {
            return 0u;
        }
        s++;
        prefix++;
    }
    return 1u;
}

static void append_str(char *dst, uint16_t max, const char *src)
{
    uint16_t len = (uint16_t)strlen(dst);
    while ((*src != '\0') && (len + 1u < max))
    {
        dst[len++] = *src++;
    }
    dst[len] = '\0';
}

static void append_u32(char *dst, uint16_t max, uint32_t value)
{
    char temp[11];
    uint8_t pos = 0u;
    uint8_t i;

    if (value == 0u)
    {
        append_str(dst, max, "0");
        return;
    }

    while ((value > 0u) && (pos < sizeof(temp)))
    {
        temp[pos++] = (char)('0' + (value % 10u));
        value /= 10u;
    }

    for (i = 0u; i < pos; i++)
    {
        char one[2];
        one[0] = temp[pos - 1u - i];
        one[1] = '\0';
        append_str(dst, max, one);
    }
}

static uint32_t parse_u32(const char **pp)
{
    uint32_t value = 0u;
    const char *p = *pp;

    while ((*p >= '0') && (*p <= '9'))
    {
        value = (value * 10u) + (uint32_t)(*p - '0');
        p++;
    }

    *pp = p;
    return value;
}

static int hex_to_nibble(char c)
{
    if ((c >= '0') && (c <= '9'))
    {
        return c - '0';
    }
    if ((c >= 'A') && (c <= 'F'))
    {
        return c - 'A' + 10;
    }
    if ((c >= 'a') && (c <= 'f'))
    {
        return c - 'a' + 10;
    }
    return -1;
}

static uint8_t queue_is_full(void)
{
    return (uint8_t)(s_at.q_count >= WONIU_AT_CMD_QUEUE_SIZE);
}

static uint8_t queue_is_empty(void)
{
    return (uint8_t)(s_at.q_count == 0u);
}

static uint8_t enqueue_kind(const char *cmd, uint16_t timeout_ms, uint8_t retry, CmdKind_t kind)
{
    CmdEntry_t *entry;
    uint16_t len;

    if ((cmd == 0) || queue_is_full())
    {
        return 0u;
    }

    len = (uint16_t)strlen(cmd);
    if (len >= WONIU_AT_CMD_MAX)
    {
        return 0u;
    }

    entry = &s_at.queue[s_at.q_head];
    memcpy(entry->cmd, cmd, len + 1u);
    entry->timeout_ms = timeout_ms;
    entry->retry_max = retry;
    entry->kind = kind;
    s_at.q_head = (uint8_t)((s_at.q_head + 1u) % WONIU_AT_CMD_QUEUE_SIZE);
    s_at.q_count++;
    return 1u;
}

static uint8_t pop_cmd(CmdEntry_t *entry)
{
    if (queue_is_empty())
    {
        return 0u;
    }

    *entry = s_at.queue[s_at.q_tail];
    s_at.q_tail = (uint8_t)((s_at.q_tail + 1u) % WONIU_AT_CMD_QUEUE_SIZE);
    s_at.q_count--;
    return 1u;
}

static void uart_start_current(void)
{
    if ((s_at.port.uart_write_byte == 0) || (s_at.active_len == 0u))
    {
        return;
    }

    s_at.tx_busy = 1u;
    s_at.tx_pos = 1u;
    s_at.port.uart_write_byte((uint8_t)s_at.active_cmd[0]);
    if (s_at.port.uart_tx_irq_enable != 0)
    {
        s_at.port.uart_tx_irq_enable(1u);
    }
}

static void start_next_cmd(void)
{
    CmdEntry_t entry;

    if (s_at.waiting_resp || s_at.tx_busy)
    {
        return;
    }

    if (!pop_cmd(&entry))
    {
        return;
    }

    memcpy(s_at.active_cmd, entry.cmd, strlen(entry.cmd) + 1u);
    s_at.active_len = (uint16_t)strlen(s_at.active_cmd);
    s_at.timeout_ms = entry.timeout_ms;
    s_at.retry_left = entry.retry_max;
    s_at.active_kind = entry.kind;
    s_at.waiting_resp = 1u;
    s_at.last_result = WONIU_AT_RESULT_NONE;
    s_at.start_ms = now_ms();

    uart_start_current();
}

static void restart_active_cmd(void)
{
    s_at.start_ms = now_ms();
    s_at.tx_pos = 0u;
    uart_start_current();
}

static void on_cmd_done(WoniuAtResult_t result)
{
    CmdKind_t kind = s_at.active_kind;

    s_at.last_result = result;
    s_at.waiting_resp = 0u;
    s_at.active_len = 0u;
    s_at.active_kind = CMD_KIND_RAW;

    if (result != WONIU_AT_RESULT_OK)
    {
        if (kind == CMD_KIND_GET_OTA_DATA)
        {
            s_at.ota_state = WONIU_AT_OTA_ERROR;
        }
        return;
    }

    switch (kind)
    {
    case CMD_KIND_INIT_Z:
        s_at.init_step = INIT_STEP_WAIT_MCUVER;
        s_at.init_wait_ms = now_ms();
        break;
    case CMD_KIND_MCUVER:
        if (s_at.ota_state == WONIU_AT_OTA_STARTED)
        {
            s_at.ota_state = WONIU_AT_OTA_REQUESTING;
        }
        else if (s_at.init_step == INIT_STEP_WAIT_MCUVER)
        {
            s_at.init_step = INIT_STEP_OTA_ON;
        }
        break;
    case CMD_KIND_OTA_ON:
        if (s_at.init_step == INIT_STEP_OTA_ON)
        {
            s_at.init_step = INIT_STEP_CONFIG;
        }
        break;
    case CMD_KIND_CONFIG:
        s_at.init_step = INIT_STEP_SID;
        break;
    case CMD_KIND_SID:
        s_at.init_step = INIT_STEP_MODE;
        break;
    case CMD_KIND_MODE:
        s_at.init_step = INIT_STEP_REBOOT;
        break;
    case CMD_KIND_OTA_COMMIT:
        if (s_at.ota.finish != 0)
        {
            (void)s_at.ota.finish();
        }
        if (s_at.ota.reboot != 0)
        {
            s_at.ota.reboot();
        }
        break;
    default:
        break;
    }
}

static void rx_ring_push(uint8_t byte)
{
    uint16_t next = (uint16_t)((s_at.rx_head + 1u) % WONIU_AT_RX_RING_SIZE);
    if (next != s_at.rx_tail)
    {
        s_at.rx_ring[s_at.rx_head] = byte;
        s_at.rx_head = next;
    }
}

static uint8_t rx_ring_pop(uint8_t *byte)
{
    if (s_at.rx_head == s_at.rx_tail)
    {
        return 0u;
    }
    *byte = s_at.rx_ring[s_at.rx_tail];
    s_at.rx_tail = (uint16_t)((s_at.rx_tail + 1u) % WONIU_AT_RX_RING_SIZE);
    return 1u;
}

static void build_mcuver(char *cmd, uint16_t max)
{
    cmd[0] = '\0';
    append_str(cmd, max, "AT+MCUVER=");
    append_str(cmd, max, WONIU_AT_VERSION);
}

static void request_next_ota_packet(void)
{
    char cmd[48];
    uint32_t remain;
    uint16_t len;

    if (s_at.ota_state == WONIU_AT_OTA_ERROR)
    {
        return;
    }

    if (s_at.ota_received >= s_at.ota_total)
    {
        s_at.ota_state = WONIU_AT_OTA_WAIT_END;
        return;
    }

    remain = s_at.ota_total - s_at.ota_received;
    len = (remain > WONIU_AT_OTA_PACKET_MAX) ? WONIU_AT_OTA_PACKET_MAX : (uint16_t)remain;

    cmd[0] = '\0';
    append_str(cmd, sizeof(cmd), "AT+GETOTADATA=");
    append_u32(cmd, sizeof(cmd), s_at.ota_seq);
    append_str(cmd, sizeof(cmd), ",");
    append_u32(cmd, sizeof(cmd), len);

    if (enqueue_kind(cmd, 5000u, 3u, CMD_KIND_GET_OTA_DATA))
    {
        s_at.ota_state = WONIU_AT_OTA_WAIT_PACKET;
    }
}

static uint8_t decode_ota_hex(const char *hex, uint16_t len)
{
    uint16_t i;

    for (i = 0u; i < len; i++)
    {
        int hi = hex_to_nibble(hex[i * 2u]);
        int lo = hex_to_nibble(hex[(i * 2u) + 1u]);
        if ((hi < 0) || (lo < 0))
        {
            return 0u;
        }
        s_at.ota_packet[i] = (uint8_t)((hi << 4) | lo);
    }
    return 1u;
}

static void handle_ota_start(const char *line)
{
    const char *p = line + strlen("AT+OTASTART=");
    uint32_t size = parse_u32(&p);

    if ((size == 0u) || (size > WONIU_AT_OTA_MAX_SIZE))
    {
        s_at.ota_state = WONIU_AT_OTA_ERROR;
        return;
    }

    if ((s_at.ota.begin != 0) && (!s_at.ota.begin(size)))
    {
        s_at.ota_state = WONIU_AT_OTA_ERROR;
        return;
    }

    s_at.ota_total = size;
    s_at.ota_received = 0u;
    s_at.ota_seq = 1u;
    s_at.ota_state = WONIU_AT_OTA_STARTED;
}

static void handle_ota_data(const char *line)
{
    const char *p = line + strlen("AT+OTADATA=");
    uint32_t seq;
    uint32_t len;

    seq = parse_u32(&p);
    if (*p != ',')
    {
        s_at.ota_state = WONIU_AT_OTA_ERROR;
        return;
    }
    p++;
    len = parse_u32(&p);
    if ((*p != ',') || (seq != s_at.ota_seq) || (len > WONIU_AT_OTA_PACKET_MAX))
    {
        s_at.ota_state = WONIU_AT_OTA_ERROR;
        return;
    }
    p++;

    if (!decode_ota_hex(p, (uint16_t)len))
    {
        s_at.ota_state = WONIU_AT_OTA_ERROR;
        return;
    }

    if ((s_at.ota.write != 0) &&
        (!s_at.ota.write(s_at.ota_received, s_at.ota_packet, (uint16_t)len)))
    {
        s_at.ota_state = WONIU_AT_OTA_ERROR;
        return;
    }

    s_at.ota_received += len;
    s_at.ota_seq++;
    s_at.ota_state = WONIU_AT_OTA_REQUESTING;
}

static void handle_ota_end(void)
{
    if (s_at.ota_received != s_at.ota_total)
    {
        s_at.ota_state = WONIU_AT_OTA_ERROR;
        return;
    }

    if ((s_at.ota.verify != 0) && (!s_at.ota.verify()))
    {
        s_at.ota_state = WONIU_AT_OTA_ERROR;
        return;
    }

    s_at.ota_state = WONIU_AT_OTA_FINISHING;
    (void)enqueue_kind("AT+MCUOTA=on,w,600", 3000u, 2u, CMD_KIND_OTA_COMMIT);
}

static void handle_putchar(const char *line)
{
    const char *data = line + strlen("+PUTCHAR=");
    const char *comma = strchr(data, ',');
    char service[32];
    uint16_t slen;

    if (comma == 0)
    {
        return;
    }

    slen = (uint16_t)(comma - data);
    if (slen >= sizeof(service))
    {
        slen = sizeof(service) - 1u;
    }
    memcpy(service, data, slen);
    service[slen] = '\0';

    if (s_at.cb.on_putchar != 0)
    {
        s_at.cb.on_putchar(service, comma + 1);
    }

    if ((strstr(comma + 1, "\"reset\":1") != 0) && (s_at.cb.on_filter_reset != 0))
    {
        if (strcmp(service, "filterElement1") == 0)
        {
            s_at.cb.on_filter_reset(1u);
        }
        else if (strcmp(service, "filterElement2") == 0)
        {
            s_at.cb.on_filter_reset(2u);
        }
    }

    if ((strcmp(service, "handClr") == 0) && (s_at.cb.on_manual_flush != 0))
    {
        s_at.cb.on_manual_flush();
    }
}

static void parse_line(const char *line)
{
    if (line[0] == '\0')
    {
        return;
    }

    if (str_eq_prefix(line, "AT+GETMCUVER"))
    {
        char cmd[32];
        s_at.version_seen = 1u;
        build_mcuver(cmd, sizeof(cmd));
        (void)enqueue_kind(cmd, 1000u, 1u, CMD_KIND_MCUVER);
        return;
    }

    if (str_eq_prefix(line, "AT+OTASTART="))
    {
        handle_ota_start(line);
        return;
    }

    if (str_eq_prefix(line, "AT+OTADATA="))
    {
        handle_ota_data(line);
        return;
    }

    if (str_eq_prefix(line, "AT+OTAEND"))
    {
        handle_ota_end();
        return;
    }

    if (str_eq_prefix(line, "AT+OTAERR"))
    {
        s_at.ota_state = WONIU_AT_OTA_ERROR;
        return;
    }

    if (str_eq_prefix(line, "+PUTCHAR="))
    {
        handle_putchar(line);
        return;
    }

    if (str_eq_prefix(line, "+STATE="))
    {
        if (strstr(line, "SERVER_CONNECT") != 0)
        {
            s_at.cloud_connected = 1u;
            if (s_at.cb.on_wifi_connected != 0)
            {
                s_at.cb.on_wifi_connected(1u);
            }
        }
        else if (strstr(line, "DISCONNECT") != 0)
        {
            s_at.cloud_connected = 0u;
            if (s_at.cb.on_wifi_connected != 0)
            {
                s_at.cb.on_wifi_connected(0u);
            }
        }
        return;
    }

    if (s_at.waiting_resp)
    {
        if (str_eq_prefix(line, "+ok"))
        {
            on_cmd_done(WONIU_AT_RESULT_OK);
            return;
        }
        if (str_eq_prefix(line, "+ERR") || str_eq_prefix(line, "ERROR"))
        {
            on_cmd_done(WONIU_AT_RESULT_ERROR);
            return;
        }
    }

    if (s_at.cb.on_unknown_line != 0)
    {
        s_at.cb.on_unknown_line(line);
    }
}

static void process_rx(void)
{
    uint8_t byte;

    while (rx_ring_pop(&byte))
    {
        if ((byte == '\r') || (byte == '\n'))
        {
            if ((s_at.line_pos > 0u) && (!s_at.line_overflow))
            {
                s_at.line[s_at.line_pos] = '\0';
                parse_line(s_at.line);
            }
            s_at.line_pos = 0u;
            s_at.line_overflow = 0u;
        }
        else if (!s_at.line_overflow)
        {
            if (s_at.line_pos < (WONIU_AT_LINE_MAX - 1u))
            {
                s_at.line[s_at.line_pos++] = (char)byte;
            }
            else
            {
                s_at.line_pos = 0u;
                s_at.line_overflow = 1u;
            }
        }
    }
}

static void process_timeout(void)
{
    if (!s_at.waiting_resp)
    {
        return;
    }

    if ((uint32_t)(now_ms() - s_at.start_ms) < s_at.timeout_ms)
    {
        return;
    }

    if (s_at.retry_left > 0u)
    {
        s_at.retry_left--;
        restart_active_cmd();
        return;
    }

    on_cmd_done(WONIU_AT_RESULT_TIMEOUT);
}

static void process_init(void)
{
    if (s_at.waiting_resp || s_at.tx_busy || !queue_is_empty())
    {
        return;
    }

    switch (s_at.init_step)
    {
    case INIT_STEP_START:
        (void)enqueue_kind("AT+Z", 1000u, 2u, CMD_KIND_INIT_Z);
        break;
    case INIT_STEP_WAIT_MCUVER:
        if (s_at.version_seen)
        {
            break;
        }
        if ((uint32_t)(now_ms() - s_at.init_wait_ms) >= 1500u)
        {
            s_at.init_step = INIT_STEP_OTA_ON;
        }
        break;
    case INIT_STEP_OTA_ON:
        (void)enqueue_kind("AT+MCUOTA=on", 1000u, 2u, CMD_KIND_OTA_ON);
        break;
    case INIT_STEP_CONFIG:
        (void)enqueue_kind(k_cmd_config, 2000u, 1u, CMD_KIND_CONFIG);
        break;
    case INIT_STEP_SID:
        (void)enqueue_kind(k_cmd_sid, 2000u, 1u, CMD_KIND_SID);
        break;
    case INIT_STEP_MODE:
        (void)enqueue_kind("AT+MODE=3", 1000u, 1u, CMD_KIND_MODE);
        break;
    case INIT_STEP_REBOOT:
        s_at.init_step = INIT_STEP_DONE;
        (void)enqueue_kind("AT+Z", 1000u, 1u, CMD_KIND_RAW);
        break;
    default:
        break;
    }
}

static void process_ota(void)
{
    if ((s_at.ota_state == WONIU_AT_OTA_REQUESTING) &&
        (!s_at.waiting_resp) && (!s_at.tx_busy) && queue_is_empty())
    {
        request_next_ota_packet();
    }
}

void WoniuAt_Init(const WoniuAtPort_t *port,
                  const WoniuAtCallbacks_t *callbacks,
                  const WoniuAtOtaPort_t *ota)
{
    memset(&s_at, 0, sizeof(s_at));

    if (port != 0)
    {
        s_at.port = *port;
    }
    if (callbacks != 0)
    {
        s_at.cb = *callbacks;
    }
    if (ota != 0)
    {
        s_at.ota = *ota;
    }

    s_at.init_step = INIT_STEP_START;
    s_at.ota_state = WONIU_AT_OTA_IDLE;
    s_at.last_result = WONIU_AT_RESULT_NONE;
}

void WoniuAt_RxByte(uint8_t byte)
{
    rx_ring_push(byte);
}

void WoniuAt_TxIrq(void)
{
    uint8_t out;

    if (!s_at.tx_busy)
    {
        return;
    }

    if (s_at.tx_pos < s_at.active_len)
    {
        out = (uint8_t)s_at.active_cmd[s_at.tx_pos++];
        s_at.port.uart_write_byte(out);
    }
    else if (s_at.tx_pos == s_at.active_len)
    {
        s_at.tx_pos++;
        s_at.port.uart_write_byte('\r');
    }
    else if (s_at.tx_pos == (s_at.active_len + 1u))
    {
        s_at.tx_pos++;
        s_at.port.uart_write_byte('\n');
    }
    else
    {
        s_at.tx_busy = 0u;
        if (s_at.port.uart_tx_irq_enable != 0)
        {
            s_at.port.uart_tx_irq_enable(0u);
        }
    }
}

void WoniuAt_Task(void)
{
    process_rx();
    process_timeout();
    process_init();
    process_ota();
    start_next_cmd();
}

uint8_t WoniuAt_QueueRaw(const char *cmd, uint16_t timeout_ms, uint8_t retry)
{
    return enqueue_kind(cmd, timeout_ms, retry, CMD_KIND_RAW);
}

uint8_t WoniuAt_RequestReport(WoniuAtReportId_t report_id)
{
    char cmd[192];
    uint32_t v1 = 0u;
    uint32_t v2 = 0u;
    uint32_t v3 = 0u;
    uint8_t type = 0u;
    uint8_t alarm = 0u;
    uint8_t left_per = 0u;
    uint16_t left_time = 0u;
    uint8_t code = 0u;

    cmd[0] = '\0';

    switch (report_id)
    {
    case WONIU_AT_REPORT_WATER:
        if ((s_at.cb.get_water == 0) || (!s_at.cb.get_water(&v1, &v2, &v3)))
        {
            return 0u;
        }
        append_str(cmd, sizeof(cmd), "AT+REPORT=water,{\"purifyWater\":");
        append_u32(cmd, sizeof(cmd), v1);
        append_str(cmd, sizeof(cmd), ",\"wasteWater\":");
        append_u32(cmd, sizeof(cmd), v2);
        append_str(cmd, sizeof(cmd), ",\"totalWater\":");
        append_u32(cmd, sizeof(cmd), v3);
        append_str(cmd, sizeof(cmd), "}");
        break;

    case WONIU_AT_REPORT_FILTER_1:
    case WONIU_AT_REPORT_FILTER_2:
        v1 = (report_id == WONIU_AT_REPORT_FILTER_1) ? 1u : 2u;
        if ((s_at.cb.get_filter == 0) ||
            (!s_at.cb.get_filter((uint8_t)v1, &type, &alarm, &left_per, &left_time)))
        {
            return 0u;
        }
        append_str(cmd, sizeof(cmd), (v1 == 1u) ? "AT+REPORT=filterElement1,{" : "AT+REPORT=filterElement2,{");
        append_str(cmd, sizeof(cmd), "\"filterType\":");
        append_u32(cmd, sizeof(cmd), type);
        append_str(cmd, sizeof(cmd), ",\"reset\":0,\"alarm\":");
        append_u32(cmd, sizeof(cmd), alarm);
        append_str(cmd, sizeof(cmd), ",\"name\":");
        append_u32(cmd, sizeof(cmd), v1);
        append_str(cmd, sizeof(cmd), ",\"id\":");
        append_u32(cmd, sizeof(cmd), v1);
        append_str(cmd, sizeof(cmd), ",\"leftPer\":");
        append_u32(cmd, sizeof(cmd), left_per);
        if (v1 == 2u)
        {
            append_str(cmd, sizeof(cmd), ",\"leftTime\":");
            append_u32(cmd, sizeof(cmd), left_time);
        }
        append_str(cmd, sizeof(cmd), "}");
        break;

    case WONIU_AT_REPORT_FAULT:
        if ((s_at.cb.get_fault == 0) || (!s_at.cb.get_fault(&code)))
        {
            return 0u;
        }
        append_str(cmd, sizeof(cmd), "AT+REPORT=commonFaultDetection,{\"code\":");
        append_u32(cmd, sizeof(cmd), code);
        append_str(cmd, sizeof(cmd), "}");
        break;

    case WONIU_AT_REPORT_WATER_SPEED:
        if ((s_at.cb.get_water_speed == 0) || (!s_at.cb.get_water_speed(&v1)))
        {
            return 0u;
        }
        append_str(cmd, sizeof(cmd), "AT+REPORT=waterSpeed,{\"waterSpeed\":");
        append_u32(cmd, sizeof(cmd), v1);
        append_str(cmd, sizeof(cmd), "}");
        break;

    default:
        return 0u;
    }

    return enqueue_kind(cmd, 3000u, 2u, CMD_KIND_REPORT);
}

uint8_t WoniuAt_RequestWifiReset(void)
{
    return enqueue_kind("AT+RESET", 3000u, 1u, CMD_KIND_RESET);
}

uint8_t WoniuAt_RequestReboot(void)
{
    return enqueue_kind("AT+Z", 1000u, 1u, CMD_KIND_RAW);
}

uint8_t WoniuAt_IsBusy(void)
{
    return (uint8_t)(s_at.waiting_resp || s_at.tx_busy || !queue_is_empty());
}

uint8_t WoniuAt_IsCloudConnected(void)
{
    return s_at.cloud_connected;
}

WoniuAtOtaState_t WoniuAt_GetOtaState(void)
{
    return s_at.ota_state;
}

WoniuAtResult_t WoniuAt_GetLastResult(void)
{
    return s_at.last_result;
}
