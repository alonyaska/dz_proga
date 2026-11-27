#ifndef BMP_ERROR_H
#define BMP_ERROR_H

typedef enum {
    BMP_OK = 0,

    /* файл и память */
    BMP_ERR_OPEN,
    BMP_ERR_READ,
    BMP_ERR_WRITE,
    BMP_ERR_NO_MEMORY,

    /* заголовки */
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

    /* пиксели */
    BMP_ERR_PIXEL_DATA,
    BMP_ERR_COLOR_INDEX,

    BMP_STATUS_COUNT
} bmp_status;

const char *bmp_strerror(bmp_status status);

#endif
