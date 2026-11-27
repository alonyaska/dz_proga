#ifndef BMP_IO_H
#define BMP_IO_H

#include "bmp/error.h"
#include "bmp/types.h"

/* Читает и проверяет файл. При ошибке image пуст. */
bmp_status bmp_load(const char *path, bmp_image *image);

bmp_status bmp_save(const char *path, const bmp_image *image);

#endif
