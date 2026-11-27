#include "bmp/parse.h"

#include "bmp/bytes.h"
#include "bmp/format.h"
#include "bmp/image.h"

static bmp_status parse_signature(const bmp_image *image) {
    const uint8_t *data = image->data;
    if (image->size < BMP_FILE_HEADER_SIZE) {
        return BMP_ERR_TRUNCATED_HEADER;
    }
    if (data[BMP_OFF_SIGNATURE] != 'B' || data[BMP_OFF_SIGNATURE + 1] != 'M') {
        return BMP_ERR_SIGNATURE;
    }
    if (bmp_read_u32(data + BMP_OFF_FILE_SIZE) != image->size) {
        return BMP_ERR_FILE_SIZE;
    }
    if (image->size < BMP_OFF_HEADER_SIZE + sizeof(uint32_t)) {
        return BMP_ERR_TRUNCATED_HEADER;
    }
    if (bmp_read_u32(data + BMP_OFF_HEADER_SIZE) != BMP_INFO_HEADER_SIZE) {
        return BMP_ERR_HEADER_SIZE;
    }
    if (image->size < BMP_HEADERS_SIZE) {
        return BMP_ERR_TRUNCATED_HEADER;
    }
    return BMP_OK;
}

static bmp_status parse_info(bmp_image *image) {
    const uint8_t *data = image->data;
    int32_t width = bmp_read_i32(data + BMP_OFF_WIDTH);
    int32_t height = bmp_read_i32(data + BMP_OFF_HEIGHT);
    if (width <= 0 || height == 0 || height == INT32_MIN) {
        return BMP_ERR_DIMENSIONS;
    }
    image->width = width;
    image->top_down = height < 0;
    image->height = height < 0 ? -height : height;

    if (bmp_read_u16(data + BMP_OFF_PLANES) != 1) {
        return BMP_ERR_PLANES;
    }
    image->bit_count = bmp_read_u16(data + BMP_OFF_BIT_COUNT);
    if (image->bit_count != BMP_BITS_8 && image->bit_count != BMP_BITS_24) {
        return BMP_ERR_BIT_COUNT;
    }
    if (bmp_read_u32(data + BMP_OFF_COMPRESSION) != BMP_COMPRESSION_RGB) {
        return BMP_ERR_COMPRESSION;
    }
    return BMP_OK;
}

static bmp_status parse_palette(bmp_image *image) {
    uint32_t used = bmp_read_u32(image->data + BMP_OFF_COLORS_USED);
    uint32_t important = bmp_read_u32(image->data + BMP_OFF_COLORS_IMPORTANT);
    if (image->bit_count == BMP_BITS_8) {
        if (used > BMP_MAX_PALETTE_COLORS) {
            return BMP_ERR_PALETTE;
        }
        image->colors_count = used == 0 ? BMP_MAX_PALETTE_COLORS : used;
    } else {
        image->colors_count = used; /* в 24 битах таблица необязательна */
    }
    if (important > image->colors_count) {
        return BMP_ERR_PALETTE;
    }
    image->palette_offset = BMP_HEADERS_SIZE;
    return BMP_OK;
}

static bmp_status check_color_indices(const bmp_image *image) {
    for (int32_t row = 0; row < image->height; ++row) {
        const uint8_t *pixels = bmp_row(image, row);
        for (int32_t col = 0; col < image->width; ++col) {
            if (pixels[col] >= image->colors_count) {
                return BMP_ERR_COLOR_INDEX;
            }
        }
    }
    return BMP_OK;
}

/* Размеры считаем в 64 битах: width и height не больше 2^31, переполнения нет. */
static bmp_status parse_layout(bmp_image *image) {
    const uint8_t *data = image->data;
    size_t size = image->size;

    uint64_t row_size = ((uint64_t)image->width * image->bit_count + BMP_ROW_ALIGN_BITS - 1) /
                        BMP_ROW_ALIGN_BITS * BMP_ROW_ALIGN_BYTES;
    uint64_t pixels_size = row_size * (uint64_t)image->height;
    if (pixels_size > size) {
        return BMP_ERR_PIXEL_DATA;
    }
    uint32_t declared = bmp_read_u32(data + BMP_OFF_IMAGE_SIZE);
    if (declared != 0 && declared != pixels_size) {
        return BMP_ERR_IMAGE_SIZE;
    }

    bmp_status status = parse_palette(image);
    if (status != BMP_OK) {
        return status;
    }

    uint64_t palette_end =
        (uint64_t)BMP_HEADERS_SIZE + (uint64_t)image->colors_count * BMP_PALETTE_ENTRY_SIZE;
    uint64_t pixels_offset = bmp_read_u32(data + BMP_OFF_PIXELS_OFFSET);
    if (pixels_offset < palette_end) {
        return palette_end > size ? BMP_ERR_PALETTE : BMP_ERR_PIXEL_OFFSET;
    }
    if (pixels_offset > size || pixels_size > size - pixels_offset) {
        return BMP_ERR_PIXEL_DATA;
    }
    image->pixels_offset = (size_t)pixels_offset;
    image->row_size = (size_t)row_size;
    return BMP_OK;
}

bmp_status bmp_parse(bmp_image *image) {
    bmp_status status = parse_signature(image);
    if (status == BMP_OK) {
        status = parse_info(image);
    }
    if (status == BMP_OK) {
        status = parse_layout(image);
    }
    if (status == BMP_OK && image->bit_count == BMP_BITS_8) {
        status = check_color_indices(image);
    }
    return status;
}
