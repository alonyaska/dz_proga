#ifndef BMP_H
#define BMP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Результат операций библиотеки. Текст ошибки можно получить через bmp_strerror. */
typedef enum {
    BMP_OK = 0,
    BMP_ERR_OPEN,
    BMP_ERR_READ,
    BMP_ERR_WRITE,
    BMP_ERR_NO_MEMORY,
    BMP_ERR_TRUNCATED_HEADER,
    BMP_ERR_SIGNATURE,
    BMP_ERR_FILE_SIZE,
    BMP_ERR_HEADER_SIZE,
    BMP_ERR_DIMENSIONS,
    BMP_ERR_PLANES,
    BMP_ERR_BIT_COUNT,
    BMP_ERR_COMPRESSION,
    BMP_ERR_IMAGE_SIZE,
    BMP_ERR_PALETTE,
    BMP_ERR_PIXEL_OFFSET,
    BMP_ERR_PIXEL_DATA,
    BMP_ERR_COLOR_INDEX
} bmp_status;

typedef struct {
    uint8_t blue;
    uint8_t green;
    uint8_t red;
} bmp_color;

/* Координаты пикселя, начало в левом нижнем углу. */
typedef struct {
    int32_t x;
    int32_t y;
} bmp_point;

/*
 * Изображение хранится как содержимое файла целиком, поля ниже — уже
 * проверенные значения из заголовков. Так запись после изменения
 * сохраняет все байты, которые утилиты не трогают.
 */
typedef struct {
    uint8_t *data;
    size_t size;
    int32_t width;
    int32_t height; /* всегда положительная */
    bool top_down; /* строки хранятся сверху вниз (отрицательная высота в заголовке) */
    uint16_t bit_count;
    uint32_t colors_count; /* число записей в таблице цветов */
    size_t palette_offset;
    size_t pixels_offset;
    size_t row_size; /* длина строки в байтах вместе с выравниванием */
} bmp_image;

/* Обнуляет структуру, после этого её можно безопасно передавать в bmp_free. */
void bmp_init(bmp_image *image);

/* Читает и проверяет файл. При ошибке image остаётся пустым. */
bmp_status bmp_load(const char *path, bmp_image *image);

bmp_status bmp_save(const char *path, const bmp_image *image);

void bmp_free(bmp_image *image);

const char *bmp_strerror(bmp_status status);

/* 8 бит — инвертирует таблицу цветов, 24 бита — каждый пиксель. */
void bmp_negate(bmp_image *image);

/* Цвет пикселя. Координаты должны быть в пределах изображения. */
bmp_color bmp_get_pixel(const bmp_image *image, bmp_point point);

bool bmp_color_equal(bmp_color lhs, bmp_color rhs);

#endif
