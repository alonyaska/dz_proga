#ifndef BMP_TYPES_H
#define BMP_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t blue;
    uint8_t green;
    uint8_t red;
} bmp_color;

/* Начало координат — левый нижний угол. */
typedef struct {
    int32_t x;
    int32_t y;
} bmp_point;

/* Файл целиком в data плюс проверенные поля заголовков. */
typedef struct {
    uint8_t *data;
    size_t size;
    int32_t width;
    int32_t height; /* всегда > 0 */
    bool top_down;
    uint16_t bit_count;
    uint32_t colors_count;
    size_t palette_offset;
    size_t pixels_offset;
    size_t row_size; /* с выравниванием */
} bmp_image;

#endif
