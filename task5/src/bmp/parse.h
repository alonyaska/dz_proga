#ifndef BMP_PARSE_H
#define BMP_PARSE_H

#include "bmp/error.h"
#include "bmp/types.h"

/* Внутренний заголовок: проверяет image->data и заполняет остальные поля. */
bmp_status bmp_parse(bmp_image *image);

#endif
