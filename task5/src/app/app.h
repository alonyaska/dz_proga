#ifndef APP_APP_H
#define APP_APP_H

#include <stdbool.h>

#include "bmp/bmp.h"

/* Коды возврата утилит. */
enum { APP_EXIT_OK = 0, APP_EXIT_ERROR = 1, APP_EXIT_DIFFERENT = 2 };

/* Проверяет число аргументов, иначе печатает ошибку и usage. */
bool app_check_args(int argc, int expected, const char *tool, const char *usage);

/* Загружает изображение, при ошибке печатает её в stderr. */
bool app_load(const char *tool, const char *path, bmp_image *image);

#endif
