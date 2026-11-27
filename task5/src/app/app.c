#include "app/app.h"

#include <stdio.h>

bool app_check_args(int argc, int expected, const char *tool, const char *usage) {
    if (argc == expected) {
        return true;
    }
    (void)fprintf(stderr, "%s: expected %d arguments, got %d\n", tool, expected - 1, argc - 1);
    (void)fprintf(stderr, "Usage: %s\n", usage);
    return false;
}

bool app_load(const char *tool, const char *path, bmp_image *image) {
    bmp_status status = bmp_load(path, image);
    if (status == BMP_OK) {
        return true;
    }
    (void)fprintf(stderr, "%s: %s: %s\n", tool, path, bmp_strerror(status));
    return false;
}
