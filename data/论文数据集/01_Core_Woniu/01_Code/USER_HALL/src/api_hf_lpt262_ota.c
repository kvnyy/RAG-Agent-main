#include "api_hf_lpt262.h"
#include "api_iap_common.h"
#include "api_hf_lpt262_crc32.h"

#define HF_OTA_APP_ADDR        APP2_START_ADDR
#define HF_OTA_FLAG_ADDR       IAP_OTAUP_FLAG_ADDR
#define HF_OTA_FLAG_VAL        IAPUP_FLAG_VAL
#define HF_OTA_MAX_SIZE        FLASH_IMAGE_SIZE
#define HF_OTA_CRC_SIZE        4

static bool hf_ota_flash_write(uint32_t offset, const uint8_t *data, uint32_t len) {
    if (data == NULL || len == 0) return false;

    if (len == 0 || offset >= HF_OTA_MAX_SIZE || len > HF_OTA_MAX_SIZE - offset)
    {
        return false;
    }
    
    uint32_t flash_addr = HF_OTA_APP_ADDR + offset;
    flash_writer_usr_word_fun(len, (uint8_t *)data, flash_addr);
    return true;
}

static bool hf_ota_flash_erase(uint32_t offset, uint32_t len) {

    if (len == 0 || offset >= HF_OTA_MAX_SIZE || len > HF_OTA_MAX_SIZE - offset)
    {
        return false;
    }

    uint32_t start_addr = HF_OTA_APP_ADDR + offset;
    uint32_t end_addr = start_addr + len;
    flash_erase_usr_fun(start_addr, end_addr);
    return true;
}

bool hf_ota_save_flag(uint32_t bin_len, uint32_t crc32) {
    IAPUP_INFO_T ota_info;
    ota_info.flag_val = HF_OTA_FLAG_VAL;
    ota_info.binfile_len = bin_len;
    ota_info.binfile_chksum = crc32;
    
    uint32_t d_erase_page_temp = HF_OTA_FLAG_ADDR / FLASH_PAGE_SIZE;
    HAL_FLASH_MainPageErase((uint8_t)d_erase_page_temp);
    
    flash_writer_usr_word_fun(sizeof(ota_info), (uint8_t *)&ota_info, HF_OTA_FLAG_ADDR);
    
    CS_FourByte_Type d_datadeal_buf;
    d_datadeal_buf.uniByte[0] = *(uint8_t *)(HF_OTA_FLAG_ADDR);
    d_datadeal_buf.uniByte[1] = *(uint8_t *)(HF_OTA_FLAG_ADDR + 1);
    d_datadeal_buf.uniByte[2] = *(uint8_t *)(HF_OTA_FLAG_ADDR + 2);
    d_datadeal_buf.uniByte[3] = *(uint8_t *)(HF_OTA_FLAG_ADDR + 3);
    if (d_datadeal_buf.uniDWord != HF_OTA_FLAG_VAL) return false;
    
    return true;
}

bool hf_ota_check_flag(void) {
    CS_FourByte_Type d_datadeal_buf;
    d_datadeal_buf.uniByte[0] = *(uint8_t *)(HF_OTA_FLAG_ADDR);
    d_datadeal_buf.uniByte[1] = *(uint8_t *)(HF_OTA_FLAG_ADDR + 1);
    d_datadeal_buf.uniByte[2] = *(uint8_t *)(HF_OTA_FLAG_ADDR + 2);
    d_datadeal_buf.uniByte[3] = *(uint8_t *)(HF_OTA_FLAG_ADDR + 3);
    return (d_datadeal_buf.uniDWord == HF_OTA_FLAG_VAL);
}

uint32_t hf_ota_calc_crc32_flash(uint32_t start_addr, uint32_t len) {
    uint32_t crc32 = 0xFFFFFFFF;
    uint32_t addr = start_addr;
    
    if (addr < HF_OTA_APP_ADDR || addr + len > HF_OTA_APP_ADDR + HF_OTA_MAX_SIZE) {
        addr = HF_OTA_APP_ADDR;
    }

    for (uint32_t i = 0; i < len; i++) {
        uint8_t byte = *(uint8_t *)addr;
        crc32 = crc32_update_byte(crc32, byte);
        addr++;
    }
    
    return crc32 ^ 0xFFFFFFFF;
}

bool hf_ota_verify_firmware(uint32_t bin_len, uint32_t expected_crc32) {
    uint32_t actual_crc32 = hf_ota_calc_crc32_flash(HF_OTA_APP_ADDR, bin_len);
    return (actual_crc32 == expected_crc32);
}

void hf_ota_register_flash_cb(wifi_ctx_t *ctx) {
    if (ctx == NULL) return;
    
    ctx->ota.flash_write_cb = hf_ota_flash_write;
    ctx->ota.flash_erase_cb = hf_ota_flash_erase;
}

#if 0
bool HF_OTA_Start(wifi_ctx_t *ctx) {
    if (ctx == NULL) return false;
    
    if (!hf_ota_check_flag()) {
        return false;
    }
    
    IAPUP_INFO_T ota_info;
    CS_FourByte_Type d_datadeal_buf;
    
    d_datadeal_buf.uniByte[0] = *(uint8_t *)(HF_OTA_FLAG_ADDR + 4);
    d_datadeal_buf.uniByte[1] = *(uint8_t *)(HF_OTA_FLAG_ADDR + 5);
    d_datadeal_buf.uniByte[2] = *(uint8_t *)(HF_OTA_FLAG_ADDR + 6);
    d_datadeal_buf.uniByte[3] = *(uint8_t *)(HF_OTA_FLAG_ADDR + 7);
    ota_info.binfile_len = d_datadeal_buf.uniDWord;
    
    d_datadeal_buf.uniByte[0] = *(uint8_t *)(HF_OTA_FLAG_ADDR + 8);
    d_datadeal_buf.uniByte[1] = *(uint8_t *)(HF_OTA_FLAG_ADDR + 9);
    d_datadeal_buf.uniByte[2] = *(uint8_t *)(HF_OTA_FLAG_ADDR + 10);
    d_datadeal_buf.uniByte[3] = *(uint8_t *)(HF_OTA_FLAG_ADDR + 11);
    ota_info.binfile_chksum = d_datadeal_buf.uniDWord;
    
    if (!hf_ota_verify_firmware(ota_info.binfile_len, ota_info.binfile_chksum)) {
        return false;
    }
    
    ctx->ota.state = HF_OTA_STATE_START;
    ctx->ota.total_size = ota_info.binfile_len;
    crc32_init();
    
    return true;
}

uint32_t hf_ota_get_max_size(void) {
    return HF_OTA_MAX_SIZE;
}

uint32_t HF_OTA_GetMaxSize(void) {
    return hf_ota_get_max_size();
}
#endif
