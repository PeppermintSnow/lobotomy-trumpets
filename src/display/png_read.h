#ifndef LCORP_TRUMPETS_PNG_READ_H
#define LCORP_TRUMPETS_PNG_READ_H

#include <png.h>
#include <stdint.h>

int png_read(uint32_t *pixels, uint32_t *master, size_t bx, size_t by, 
             uint8_t flip_x, uint8_t flip_y, char *path);

#endif
