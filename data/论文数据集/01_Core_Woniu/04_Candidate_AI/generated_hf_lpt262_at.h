#ifndef GENERATED_HF_LPT262_AT_H
#define GENERATED_HF_LPT262_AT_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#ifndef WONIU_AT_VERSION
#define WONIU_AT_VERSION "1.0.0"
#endif

#define WONIU_AT_RX_RING_SIZE       1024u
#define WONIU_AT_CMD_QUEUE_SIZE     4u
#define WONIU_AT_CMD_MAX            768u
#define WONIU_AT_LINE_MAX           1152u
#define WONIU_AT_OTA_PACKET_MAX     512u
#define WONIU_AT_OTA_MAX_SIZE       (192ul * 1024ul)

typedef enum
{
    WONIU_AT_RESULT_NONE = 0,
    WONIU_AT_RESULT_OK,
    WONIU_AT_RESULT_ERROR,
    WONIU_AT_RESULT_TIMEOUT,
} WoniuAtResult_t;

typedef enum
{
    WONIU_AT_REPORT_WATER = 0,
    WONIU_AT_REPORT_FILTER_1,
    WONIU_AT_REPORT_FILTER_2,
    WONIU_AT_REPORT_FAULT,
    WONIU_AT_REPORT_WATER_SPEED,
} WoniuAtReportId_t;

typedef enum
{
    WONIU_AT_OTA_IDLE = 0,
    WONIU_AT_OTA_STARTED,
    WONIU_AT_OTA_REQUESTING,
    WONIU_AT_OTA_WAIT_PACKET,
    WONIU_AT_OTA_WAIT_END,
    WONIU_AT_OTA_FINISHING,
    WONIU_AT_OTA_ERROR,
} WoniuAtOtaState_t;

typedef struct
{
    uint32_t (*now_ms)(void);
    void (*uart_write_byte)(uint8_t byte);
    void (*uart_tx_irq_enable)(uint8_t enable);
} WoniuAtPort_t;

typedef struct
{
    uint8_t (*begin)(uint32_t total_size);
    uint8_t (*write)(uint32_t offset, const uint8_t *data, uint16_t len);
    uint8_t (*verify)(void);
    uint8_t (*finish)(void);
    void (*reboot)(void);
} WoniuAtOtaPort_t;

typedef struct
{
    void (*on_wifi_connected)(uint8_t connected);
    void (*on_factory_mode)(uint8_t enabled);
    void (*on_putchar)(const char *service, const char *json);
    void (*on_filter_reset)(uint8_t filter_id);
    void (*on_manual_flush)(void);
    void (*on_unknown_line)(const char *line);

    uint8_t (*get_water)(uint32_t *purify, uint32_t *waste, uint32_t *total);
    uint8_t (*get_filter)(uint8_t id,
                          uint8_t *filter_type,
                          uint8_t *alarm,
                          uint8_t *left_per,
                          uint16_t *left_time);
    uint8_t (*get_fault)(uint8_t *code);
    uint8_t (*get_water_speed)(uint32_t *speed);
} WoniuAtCallbacks_t;

void WoniuAt_Init(const WoniuAtPort_t *port,
                  const WoniuAtCallbacks_t *callbacks,
                  const WoniuAtOtaPort_t *ota);
void WoniuAt_RxByte(uint8_t byte);
void WoniuAt_TxIrq(void);
void WoniuAt_Task(void);

uint8_t WoniuAt_QueueRaw(const char *cmd, uint16_t timeout_ms, uint8_t retry);
uint8_t WoniuAt_RequestReport(WoniuAtReportId_t report_id);
uint8_t WoniuAt_RequestWifiReset(void);
uint8_t WoniuAt_RequestReboot(void);
uint8_t WoniuAt_IsBusy(void);
uint8_t WoniuAt_IsCloudConnected(void);
WoniuAtOtaState_t WoniuAt_GetOtaState(void);
WoniuAtResult_t WoniuAt_GetLastResult(void);

#ifdef __cplusplus
}
#endif

#endif
