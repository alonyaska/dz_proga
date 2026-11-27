#ifndef BMP_BYTES_H
#define BMP_BYTES_H

#include <stdint.h>

/* Внутренний заголовок: чтение little-endian чисел. */

uint16_t bmp_read_u16(const uint8_t *src);
uint32_t bmp_read_u32(const uint8_t *src);
int32_t bmp_read_i32(const uint8_t *src);

#endif
