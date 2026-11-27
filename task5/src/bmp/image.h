#ifndef BMP_IMAGE_H
#define BMP_IMAGE_H

#include "bmp/types.h"

void bmp_init(bmp_image *image);
void bmp_free(bmp_image *image);

/* 8 бит — инверсия таблицы цветов, 24 бита — инверсия пикселей. */
void bmp_negate(bmp_image *image);

/* Строка в файле по номеру снизу. */
const uint8_t *bmp_row(const bmp_image *image, int32_t row);

/* Координаты должны быть в пределах изображения. */
bmp_color bmp_get_pixel(const bmp_image *image, bmp_point point);

bool bmp_color_equal(bmp_color lhs, bmp_color rhs);

#endif
