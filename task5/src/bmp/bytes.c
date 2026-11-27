#include "bmp/bytes.h"

enum { SHIFT_1 = 8U, SHIFT_2 = 16U, SHIFT_3 = 24U };

uint16_t bmp_read_u16(const uint8_t *src) {
    return (uint16_t)((uint32_t)src[0] | ((uint32_t)src[1] << SHIFT_1));
}

uint32_t bmp_read_u32(const uint8_t *src) {
    return (uint32_t)src[0] | ((uint32_t)src[1] << SHIFT_1) | ((uint32_t)src[2] << SHIFT_2) |
           ((uint32_t)src[3] << SHIFT_3);
}

int32_t bmp_read_i32(const uint8_t *src) {
    uint32_t value = bmp_read_u32(src);
    if (value <= (uint32_t)INT32_MAX) {
        return (int32_t)value;
    }
    return -(int32_t)(~value) - 1;
}
