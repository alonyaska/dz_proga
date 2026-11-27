#include "bmp.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

enum {
    EXPECTED_ARGC = 3,
    EXIT_SAME = 0,
    EXIT_ERROR = 1,
    EXIT_DIFFERENT = 2,
    MAX_REPORTED_PIXELS = 100
};

/* Печатает первые различающиеся пиксели, возвращает true, если различия есть. */
static bool report_differences(const bmp_image *first, const bmp_image *second) {
    int reported = 0;
    /* обход от левого нижнего угла: сначала по x, потом по y */
    for (int32_t row = 0; row < first->height && reported < MAX_REPORTED_PIXELS; ++row) {
        for (int32_t col = 0; col < first->width && reported < MAX_REPORTED_PIXELS; ++col) {
            bmp_point point = {.x = col, .y = row};
            if (bmp_color_equal(bmp_get_pixel(first, point), bmp_get_pixel(second, point))) {
                continue;
            }
            if (reported == 0) {
                (void)fprintf(stderr, "Next pixels are different:\n");
            }
            (void)fprintf(stderr, "x%-6d y%-6d\n", (int)col, (int)row);
            ++reported;
        }
    }
    return reported > 0;
}

static int compare(const char *first_path, const bmp_image *first, const char *second_path,
                   const bmp_image *second) {
    if (first->bit_count != second->bit_count) {
        (void)fprintf(
            stderr, "comparer: images have different bit depth (%s: %u bit, %s: %u bit)\n",
            first_path, (unsigned)first->bit_count, second_path, (unsigned)second->bit_count);
        return EXIT_ERROR;
    }
    if (first->width != second->width || first->height != second->height) {
        (void)fprintf(stderr, "comparer: images have different sizes (%s: %dx%d, %s: %dx%d)\n",
                      first_path, (int)first->width, (int)first->height, second_path,
                      (int)second->width, (int)second->height);
        return EXIT_ERROR;
    }
    if (report_differences(first, second)) {
        return EXIT_DIFFERENT;
    }
    (void)printf("Images are same\n");
    return EXIT_SAME;
}

int main(int argc, char **argv) {
    if (argc != EXPECTED_ARGC) {
        (void)fprintf(stderr, "comparer: expected 2 arguments, got %d\n", argc - 1);
        (void)fprintf(stderr, "Usage: comparer image1.bmp image2.bmp\n");
        return EXIT_ERROR;
    }

    bmp_image first;
    bmp_image second;
    bmp_status status = bmp_load(argv[1], &first);
    if (status != BMP_OK) {
        (void)fprintf(stderr, "comparer: %s: %s\n", argv[1], bmp_strerror(status));
        return EXIT_ERROR;
    }
    status = bmp_load(argv[2], &second);
    if (status != BMP_OK) {
        (void)fprintf(stderr, "comparer: %s: %s\n", argv[2], bmp_strerror(status));
        bmp_free(&first);
        return EXIT_ERROR;
    }

    int result = compare(argv[1], &first, argv[2], &second);
    bmp_free(&first);
    bmp_free(&second);
    return result;
}
