#include "bmp/error.h"

#include <stddef.h>

static const char *const MESSAGES[BMP_STATUS_COUNT] = {
    [BMP_OK] = "success",

    [BMP_ERR_OPEN] = "cannot open file",
    [BMP_ERR_READ] = "error while reading file",
    [BMP_ERR_WRITE] = "error while writing file",
    [BMP_ERR_NO_MEMORY] = "not enough memory",

    [BMP_ERR_TRUNCATED_HEADER] = "file is too small to contain BMP headers",
    [BMP_ERR_SIGNATURE] = "not a BMP file (signature 'BM' not found)",
    [BMP_ERR_FILE_SIZE] = "file size in header does not match actual file size",
    [BMP_ERR_HEADER_SIZE] = "unsupported info header (only 40-byte BITMAPINFOHEADER)",
    [BMP_ERR_DIMENSIONS] = "invalid image width or height",
    [BMP_ERR_PLANES] = "invalid number of color planes (must be 1)",
    [BMP_ERR_BIT_COUNT] = "unsupported bit count (only 8 and 24 are supported)",
    [BMP_ERR_COMPRESSION] = "compressed images are not supported",
    [BMP_ERR_IMAGE_SIZE] = "image size in header does not match image dimensions",
    [BMP_ERR_PALETTE] = "invalid color table size",
    [BMP_ERR_PIXEL_OFFSET] = "invalid pixel data offset",

    [BMP_ERR_PIXEL_DATA] = "pixel data is truncated",
    [BMP_ERR_COLOR_INDEX] = "pixel refers to a color outside of the color table",
};

const char *bmp_strerror(bmp_status status) {
    if ((int)status < 0 || status >= BMP_STATUS_COUNT || MESSAGES[status] == NULL) {
        return "unknown error";
    }
    return MESSAGES[status];
}
