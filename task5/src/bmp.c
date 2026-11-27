#include "bmp.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    FILE_HEADER_SIZE = 14,
    INFO_HEADER_SIZE = 40,
    HEADERS_SIZE = FILE_HEADER_SIZE + INFO_HEADER_SIZE,

    /* смещения полей BITMAPFILEHEADER */
    OFF_SIGNATURE = 0,
    OFF_FILE_SIZE = 2,
    OFF_PIXELS_OFFSET = 10,

    /* смещения полей BITMAPINFOHEADER от начала файла */
    OFF_HEADER_SIZE = 14,
    OFF_WIDTH = 18,
    OFF_HEIGHT = 22,
    OFF_PLANES = 26,
    OFF_BIT_COUNT = 28,
    OFF_COMPRESSION = 30,
    OFF_IMAGE_SIZE = 34,
    OFF_COLORS_USED = 46,
    OFF_COLORS_IMPORTANT = 50,

    PALETTE_ENTRY_SIZE = 4,
    MAX_PALETTE_COLORS = 256,
    BYTES_PER_PIXEL_24 = 3,
    BITS_8 = 8,
    BITS_24 = 24,
    BITS_PER_BYTE = 8,
    ROW_ALIGN_BITS = 32,
    ROW_ALIGN_BYTES = 4,
    COMPRESSION_RGB = 0,

    READ_CHUNK = 64 * 1024
};

static const uint32_t SHIFT_BYTE1 = 8U;
static const uint32_t SHIFT_BYTE2 = 16U;
static const uint32_t SHIFT_BYTE3 = 24U;

static const uint8_t SIGNATURE_B = 'B';
static const uint8_t SIGNATURE_M = 'M';
static const uint8_t COLOR_MAX = 0xFF;

static uint16_t read_u16(const uint8_t *src) {
    return (uint16_t)((uint32_t)src[0] | ((uint32_t)src[1] << SHIFT_BYTE1));
}

static uint32_t read_u32(const uint8_t *src) {
    return (uint32_t)src[0] | ((uint32_t)src[1] << SHIFT_BYTE1) |
           ((uint32_t)src[2] << SHIFT_BYTE2) | ((uint32_t)src[3] << SHIFT_BYTE3);
}

static int32_t read_i32(const uint8_t *src) {
    uint32_t value = read_u32(src);
    if (value <= (uint32_t)INT32_MAX) {
        return (int32_t)value;
    }
    /* дополнительный код без implementation-defined преобразования */
    return -(int32_t)(~value) - 1;
}

void bmp_init(bmp_image *image) {
    bmp_image empty = {0};
    *image = empty;
}

void bmp_free(bmp_image *image) {
    free(image->data);
    bmp_init(image);
}

const char *bmp_strerror(bmp_status status) {
    switch (status) {
    case BMP_OK:
        return "success";
    case BMP_ERR_OPEN:
        return "cannot open file";
    case BMP_ERR_READ:
        return "error while reading file";
    case BMP_ERR_WRITE:
        return "error while writing file";
    case BMP_ERR_NO_MEMORY:
        return "not enough memory";
    case BMP_ERR_TRUNCATED_HEADER:
        return "file is too small to contain BMP headers";
    case BMP_ERR_SIGNATURE:
        return "not a BMP file (signature 'BM' not found)";
    case BMP_ERR_FILE_SIZE:
        return "file size in header does not match actual file size";
    case BMP_ERR_HEADER_SIZE:
        return "unsupported info header (only BITMAPINFOHEADER of 40 bytes is supported)";
    case BMP_ERR_DIMENSIONS:
        return "invalid image width or height";
    case BMP_ERR_PLANES:
        return "invalid number of color planes (must be 1)";
    case BMP_ERR_BIT_COUNT:
        return "unsupported bit count (only 8 and 24 bits per pixel are supported)";
    case BMP_ERR_COMPRESSION:
        return "compressed images are not supported";
    case BMP_ERR_IMAGE_SIZE:
        return "image size in header does not match image dimensions";
    case BMP_ERR_PALETTE:
        return "invalid color table size";
    case BMP_ERR_PIXEL_OFFSET:
        return "invalid pixel data offset";
    case BMP_ERR_PIXEL_DATA:
        return "pixel data is truncated";
    case BMP_ERR_COLOR_INDEX:
        return "pixel refers to a color outside of the color table";
    }
    return "unknown error";
}

static bmp_status read_file(const char *path, uint8_t **out_data, size_t *out_size) {
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        return BMP_ERR_OPEN;
    }

    uint8_t *data = NULL;
    size_t size = 0;
    size_t capacity = 0;
    bmp_status status = BMP_OK;

    for (;;) {
        if (size == capacity) {
            if (capacity > SIZE_MAX / 2 - READ_CHUNK) {
                status = BMP_ERR_NO_MEMORY;
                break;
            }
            size_t new_capacity = capacity * 2 + READ_CHUNK;
            uint8_t *grown = realloc(data, new_capacity);
            if (grown == NULL) {
                status = BMP_ERR_NO_MEMORY;
                break;
            }
            data = grown;
            capacity = new_capacity;
        }
        size_t wanted = capacity - size;
        size_t got = fread(data + size, 1, wanted, file);
        size += got;
        if (got < wanted) {
            if (ferror(file) != 0) {
                status = BMP_ERR_READ;
            }
            break;
        }
    }

    if (fclose(file) != 0 && status == BMP_OK) {
        status = BMP_ERR_READ;
    }
    if (status != BMP_OK) {
        free(data);
        return status;
    }
    *out_data = data;
    *out_size = size;
    return BMP_OK;
}

static const uint8_t *stored_row(const bmp_image *image, int32_t row) {
    int32_t stored = image->top_down ? image->height - 1 - row : row;
    return image->data + image->pixels_offset + (size_t)stored * image->row_size;
}

static bmp_status check_color_indices(const bmp_image *image) {
    for (int32_t row = 0; row < image->height; ++row) {
        const uint8_t *pixels = stored_row(image, row);
        for (int32_t col = 0; col < image->width; ++col) {
            if (pixels[col] >= image->colors_count) {
                return BMP_ERR_COLOR_INDEX;
            }
        }
    }
    return BMP_OK;
}

static bmp_status parse_dimensions(const uint8_t *data, bmp_image *image) {
    int32_t width = read_i32(data + OFF_WIDTH);
    int32_t height = read_i32(data + OFF_HEIGHT);
    if (width <= 0 || height == 0 || height == INT32_MIN) {
        return BMP_ERR_DIMENSIONS;
    }
    image->width = width;
    image->top_down = height < 0;
    image->height = height < 0 ? -height : height;

    if (read_u16(data + OFF_PLANES) != 1) {
        return BMP_ERR_PLANES;
    }
    image->bit_count = read_u16(data + OFF_BIT_COUNT);
    if (image->bit_count != BITS_8 && image->bit_count != BITS_24) {
        return BMP_ERR_BIT_COUNT;
    }
    if (read_u32(data + OFF_COMPRESSION) != COMPRESSION_RGB) {
        return BMP_ERR_COMPRESSION;
    }
    return BMP_OK;
}

static bmp_status parse_palette(const uint8_t *data, bmp_image *image) {
    uint32_t colors_used = read_u32(data + OFF_COLORS_USED);
    uint32_t colors_important = read_u32(data + OFF_COLORS_IMPORTANT);
    if (image->bit_count == BITS_8) {
        if (colors_used > MAX_PALETTE_COLORS) {
            return BMP_ERR_PALETTE;
        }
        image->colors_count = colors_used == 0 ? MAX_PALETTE_COLORS : colors_used;
    } else {
        /* у 24-битных изображений таблица цветов необязательна и на пиксели не влияет */
        image->colors_count = colors_used;
    }
    if (colors_important > image->colors_count) {
        return BMP_ERR_PALETTE;
    }
    image->palette_offset = HEADERS_SIZE;
    return BMP_OK;
}

static bmp_status parse(bmp_image *image) {
    const uint8_t *data = image->data;
    size_t size = image->size;

    if (size < FILE_HEADER_SIZE) {
        return BMP_ERR_TRUNCATED_HEADER;
    }
    if (data[OFF_SIGNATURE] != SIGNATURE_B || data[OFF_SIGNATURE + 1] != SIGNATURE_M) {
        return BMP_ERR_SIGNATURE;
    }
    if (read_u32(data + OFF_FILE_SIZE) != size) {
        return BMP_ERR_FILE_SIZE;
    }
    if (size < OFF_HEADER_SIZE + sizeof(uint32_t)) {
        return BMP_ERR_TRUNCATED_HEADER;
    }
    if (read_u32(data + OFF_HEADER_SIZE) != INFO_HEADER_SIZE) {
        return BMP_ERR_HEADER_SIZE;
    }
    if (size < HEADERS_SIZE) {
        return BMP_ERR_TRUNCATED_HEADER;
    }

    bmp_status status = parse_dimensions(data, image);
    if (status != BMP_OK) {
        return status;
    }

    /* 64-битная арифметика: ширина и высота не больше 2^31, переполнения нет */
    uint64_t row_size = ((uint64_t)image->width * image->bit_count + ROW_ALIGN_BITS - 1) /
                        ROW_ALIGN_BITS * ROW_ALIGN_BYTES;
    uint64_t pixels_size = row_size * (uint64_t)image->height;
    if (pixels_size > size) {
        return BMP_ERR_PIXEL_DATA;
    }
    uint32_t declared_image_size = read_u32(data + OFF_IMAGE_SIZE);
    if (declared_image_size != 0 && declared_image_size != pixels_size) {
        return BMP_ERR_IMAGE_SIZE;
    }

    status = parse_palette(data, image);
    if (status != BMP_OK) {
        return status;
    }

    uint64_t palette_end =
        (uint64_t)HEADERS_SIZE + (uint64_t)image->colors_count * PALETTE_ENTRY_SIZE;
    uint64_t pixels_offset = read_u32(data + OFF_PIXELS_OFFSET);
    if (pixels_offset < palette_end) {
        /* смещение указывает внутрь заголовков или таблицы цветов */
        return palette_end > size ? BMP_ERR_PALETTE : BMP_ERR_PIXEL_OFFSET;
    }
    if (pixels_offset > size || pixels_size > size - pixels_offset) {
        return BMP_ERR_PIXEL_DATA;
    }
    image->pixels_offset = (size_t)pixels_offset;
    image->row_size = (size_t)row_size;

    if (image->bit_count == BITS_8) {
        return check_color_indices(image);
    }
    return BMP_OK;
}

bmp_status bmp_load(const char *path, bmp_image *image) {
    bmp_init(image);
    bmp_status status = read_file(path, &image->data, &image->size);
    if (status != BMP_OK) {
        bmp_init(image);
        return status;
    }
    status = parse(image);
    if (status != BMP_OK) {
        bmp_free(image);
    }
    return status;
}

bmp_status bmp_save(const char *path, const bmp_image *image) {
    FILE *file = fopen(path, "wb");
    if (file == NULL) {
        return BMP_ERR_OPEN;
    }
    bmp_status status = BMP_OK;
    if (fwrite(image->data, 1, image->size, file) != image->size) {
        status = BMP_ERR_WRITE;
    }
    if (fclose(file) != 0) {
        status = BMP_ERR_WRITE;
    }
    return status;
}

static void invert_bytes(uint8_t *bytes, size_t count) {
    for (size_t i = 0; i < count; ++i) {
        bytes[i] = (uint8_t)(COLOR_MAX - bytes[i]);
    }
}

void bmp_negate(bmp_image *image) {
    if (image->bit_count == BITS_8) {
        for (uint32_t i = 0; i < image->colors_count; ++i) {
            /* синий, зелёный, красный; четвёртый (зарезервированный) байт не трогаем */
            invert_bytes(image->data + image->palette_offset + (size_t)i * PALETTE_ENTRY_SIZE,
                         BYTES_PER_PIXEL_24);
        }
        return;
    }
    size_t meaningful = (size_t)image->width * BYTES_PER_PIXEL_24;
    for (int32_t row = 0; row < image->height; ++row) {
        /* байты выравнивания в конце строки оставляем как есть */
        invert_bytes(image->data + image->pixels_offset + (size_t)row * image->row_size,
                     meaningful);
    }
}

bmp_color bmp_get_pixel(const bmp_image *image, bmp_point point) {
    const uint8_t *pixels = stored_row(image, point.y);
    int32_t col = point.x;
    const uint8_t *color = NULL;
    if (image->bit_count == BITS_8) {
        color = image->data + image->palette_offset + (size_t)pixels[col] * PALETTE_ENTRY_SIZE;
    } else {
        color = pixels + (size_t)col * BYTES_PER_PIXEL_24;
    }
    bmp_color result = {.blue = color[0], .green = color[1], .red = color[2]};
    return result;
}

bool bmp_color_equal(bmp_color lhs, bmp_color rhs) {
    return lhs.blue == rhs.blue && lhs.green == rhs.green && lhs.red == rhs.red;
}
