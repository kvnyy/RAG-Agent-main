#ifndef HF_LPT262_CRC32_H
#define HF_LPT262_CRC32_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

void crc32_init(void);

uint32_t crc32_calc(const uint8_t *data, uint32_t len);

uint32_t crc32_update(uint32_t crc, const uint8_t *data, uint32_t len);

uint32_t crc32_update_byte(uint32_t crc, uint8_t byte);

#ifdef __cplusplus
}
#endif

#endif
