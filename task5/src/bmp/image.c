#include "bmp/image.h"

#include <stdlib.h>

#include "bmp/format.h"

static const uint8_t COLOR_MAX = 0xFF;

void bmp_init(bmp_image *image) {
    bmp_image empty = {0};
    *image = empty;
}

void bmp_free(bmp_image *image) {
    free(image->data);
    bmp_init(image);
}

const uint8_t *bmp_row(const bmp_image *image, int32_t row) {
    int32_t stored = image->top_down ? image->height - 1 - row : row;
    return image->data + image->pixels_offset + (size_t)stored * image->row_size;
}

static void invert_bytes(uint8_t *bytes, size_t count) {
    for (size_t i = 0; i < count; ++i) {
        bytes[i] = (uint8_t)(COLOR_MAX - bytes[i]);
    }
}

static void negate_palette(bmp_image *image) {
    for (uint32_t i = 0; i < image->colors_count; ++i) {
        uint8_t *entry = image->data + image->palette_offset + (size_t)i * BMP_PALETTE_ENTRY_SIZE;
        invert_bytes(entry, BMP_BYTES_PER_PIXEL_24); /* четвёртый байт не трогаем */
    }
}

static void negate_pixels(bmp_image *image) {
    size_t used = (size_t)image->width * BMP_BYTES_PER_PIXEL_24;
    for (int32_t row = 0; row < image->height; ++row) {
        /* выравнивание в конце строки не трогаем */
        invert_bytes(image->data + image->pixels_offset + (size_t)row * image->row_size, used);
    }
}

void bmp_negate(bmp_image *image) {
    if (image->bit_count == BMP_BITS_8) {
        negate_palette(image);
    } else {
        negate_pixels(image);
    }
}

bmp_color bmp_get_pixel(const bmp_image *image, bmp_point point) {
    const uint8_t *row = bmp_row(image, point.y);
    const uint8_t *color = NULL;
    if (image->bit_count == BMP_BITS_8) {
        size_t index = row[point.x];
        color = image->data + image->palette_offset + index * BMP_PALETTE_ENTRY_SIZE;
    } else {
        color = row + (size_t)point.x * BMP_BYTES_PER_PIXEL_24;
    }
    bmp_color result = {.blue = color[0], .green = color[1], .red = color[2]};
    return result;
}

bool bmp_color_equal(bmp_color lhs, bmp_color rhs) {
    return lhs.blue == rhs.blue && lhs.green == rhs.green && lhs.red == rhs.red;
}
