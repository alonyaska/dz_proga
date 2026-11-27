#include "bmp/io.h"

#include <stdio.h>
#include <stdlib.h>

#include "bmp/image.h"
#include "bmp/parse.h"

enum { READ_CHUNK = 64 * 1024 };

static bmp_status grow(uint8_t **data, size_t *capacity) {
    if (*capacity > SIZE_MAX / 2 - READ_CHUNK) {
        return BMP_ERR_NO_MEMORY;
    }
    size_t new_capacity = *capacity * 2 + READ_CHUNK;
    uint8_t *grown = realloc(*data, new_capacity);
    if (grown == NULL) {
        return BMP_ERR_NO_MEMORY;
    }
    *data = grown;
    *capacity = new_capacity;
    return BMP_OK;
}

static bmp_status read_all(FILE *file, uint8_t **data, size_t *size) {
    size_t capacity = 0;
    for (;;) {
        if (*size == capacity) {
            bmp_status status = grow(data, &capacity);
            if (status != BMP_OK) {
                return status;
            }
        }
        size_t wanted = capacity - *size;
        *size += fread(*data + *size, 1, wanted, file);
        if (*size < capacity) {
            return ferror(file) != 0 ? BMP_ERR_READ : BMP_OK;
        }
    }
}

static bmp_status read_file(const char *path, bmp_image *image) {
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        return BMP_ERR_OPEN;
    }
    bmp_status status = read_all(file, &image->data, &image->size);
    if (fclose(file) != 0 && status == BMP_OK) {
        status = BMP_ERR_READ;
    }
    return status;
}

bmp_status bmp_load(const char *path, bmp_image *image) {
    bmp_init(image);
    bmp_status status = read_file(path, image);
    if (status == BMP_OK) {
        status = bmp_parse(image);
    }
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
