#include <stdio.h>

#include "app/app.h"

enum { ARGC = 3 };

int main(int argc, char **argv) {
    if (!app_check_args(argc, ARGC, "converter", "converter input.bmp output.bmp")) {
        return APP_EXIT_ERROR;
    }

    bmp_image image;
    if (!app_load("converter", argv[1], &image)) {
        return APP_EXIT_ERROR;
    }

    bmp_negate(&image);
    bmp_status status = bmp_save(argv[2], &image);
    bmp_free(&image);
    if (status != BMP_OK) {
        (void)fprintf(stderr, "converter: %s: %s\n", argv[2], bmp_strerror(status));
        return APP_EXIT_ERROR;
    }
    return APP_EXIT_OK;
}
