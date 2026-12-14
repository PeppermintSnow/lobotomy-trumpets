#ifndef PNG_READ_H
#define PNG_READ_H

#include <png.h>
#include <stdint.h>

int png_read(uint32_t *pixels, size_t bx, size_t by, uint8_t flip_x,
             uint8_t flip_y, uint8_t alpha, char *path);

#endif
