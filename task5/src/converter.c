#include "bmp.h"

#include <stdio.h>

enum { EXPECTED_ARGC = 3, EXIT_OK = 0, EXIT_ERROR = 1 };

int main(int argc, char **argv) {
    if (argc != EXPECTED_ARGC) {
        (void)fprintf(stderr, "converter: expected 2 arguments, got %d\n", argc - 1);
        (void)fprintf(stderr, "Usage: converter input.bmp output.bmp\n");
        return EXIT_ERROR;
    }
    const char *input_path = argv[1];
    const char *output_path = argv[2];

    bmp_image image;
    bmp_status status = bmp_load(input_path, &image);
    if (status != BMP_OK) {
        (void)fprintf(stderr, "converter: %s: %s\n", input_path, bmp_strerror(status));
        return EXIT_ERROR;
    }

    bmp_negate(&image);

    status = bmp_save(output_path, &image);
    bmp_free(&image);
    if (status != BMP_OK) {
        (void)fprintf(stderr, "converter: %s: %s\n", output_path, bmp_strerror(status));
        return EXIT_ERROR;
    }
    return EXIT_OK;
}
