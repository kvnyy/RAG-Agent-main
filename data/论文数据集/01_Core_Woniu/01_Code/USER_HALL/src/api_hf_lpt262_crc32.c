#include "api_hf_lpt262_crc32.h"

#define CRC32_POLY 0xEDB88320

static uint32_t crc32_table[256];
static bool crc32_initialized = false;

void crc32_init(void) {
    if (crc32_initialized) return;
    
    uint32_t crc;
    for (int i = 0; i < 256; i++) {
        crc = i;
        for (int j = 0; j < 8; j++) {
            crc = (crc >> 1) ^ (crc & 1 ? CRC32_POLY : 0);
        }
        crc32_table[i] = crc;
    }
    
    crc32_initialized = true;
}

uint32_t crc32_calc(const uint8_t *data, uint32_t len) {
    uint32_t crc = 0xFFFFFFFF;
    for (uint32_t i = 0; i < len; i++) {
        crc = crc32_table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
    }
    return crc ^ 0xFFFFFFFF;
}

uint32_t crc32_update(uint32_t crc, const uint8_t *data, uint32_t len) {
    for (uint32_t i = 0; i < len; i++) {
        crc = crc32_table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
    }
    return crc;
}

uint32_t crc32_update_byte(uint32_t crc, uint8_t byte) {
    return crc32_table[(crc ^ byte) & 0xFF] ^ (crc >> 8);
}
