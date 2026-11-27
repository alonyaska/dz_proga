#include <stdio.h>

#include "app/app.h"

enum { ARGC = 3, MAX_REPORTED = 100 };

/* Печатает первые различия в порядке от левого нижнего угла. */
static bool report_differences(const bmp_image *first, const bmp_image *second) {
    int reported = 0;
    for (int32_t y = 0; y < first->height && reported < MAX_REPORTED; ++y) {
        for (int32_t x = 0; x < first->width && reported < MAX_REPORTED; ++x) {
            bmp_point point = {.x = x, .y = y};
            if (bmp_color_equal(bmp_get_pixel(first, point), bmp_get_pixel(second, point))) {
                continue;
            }
            if (reported == 0) {
                (void)fprintf(stderr, "Next pixels are different:\n");
            }
            (void)fprintf(stderr, "x%-6d y%-6d\n", (int)x, (int)y);
            ++reported;
        }
    }
    return reported > 0;
}

static bool comparable(const bmp_image *first, const bmp_image *second) {
    if (first->bit_count != second->bit_count) {
        (void)fprintf(stderr, "comparer: images have different bit depth (%u and %u)\n",
                      (unsigned)first->bit_count, (unsigned)second->bit_count);
        return false;
    }
    if (first->width != second->width || first->height != second->height) {
        (void)fprintf(stderr, "comparer: images have different sizes (%dx%d and %dx%d)\n",
                      (int)first->width, (int)first->height, (int)second->width,
                      (int)second->height);
        return false;
    }
    return true;
}

static int compare(const bmp_image *first, const bmp_image *second) {
    if (!comparable(first, second)) {
        return APP_EXIT_ERROR;
    }
    if (report_differences(first, second)) {
        return APP_EXIT_DIFFERENT;
    }
    (void)printf("Images are same\n");
    return APP_EXIT_OK;
}

int main(int argc, char **argv) {
    if (!app_check_args(argc, ARGC, "comparer", "comparer image1.bmp image2.bmp")) {
        return APP_EXIT_ERROR;
    }

    bmp_image first;
    if (!app_load("comparer", argv[1], &first)) {
        return APP_EXIT_ERROR;
    }
    bmp_image second;
    if (!app_load("comparer", argv[2], &second)) {
        bmp_free(&first);
        return APP_EXIT_ERROR;
    }

    int result = compare(&first, &second);
    bmp_free(&first);
    bmp_free(&second);
    return result;
}
