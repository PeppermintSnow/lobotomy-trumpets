#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <png.h>

#include "../app.h"
#include "trumpet_load.h"

// loads a png image to 
static int trumpet_png_load(uint32_t *pixels, uint32_t *master, size_t bx, 
                           size_t by, uint8_t flip_x, uint8_t flip_y, 
                           char *path) {
    png_image img;
    memset(&img, 0, sizeof(img));
    img.version = PNG_IMAGE_VERSION;

    if (!png_image_begin_read_from_file(&img, path)) {
        perror("failed to read png");
        return EXIT_FAILURE;
    }

    img.format = PNG_FORMAT_ARGB;

    size_t bufsiz = PNG_IMAGE_SIZE(img);
    png_bytep buf;
    buf = malloc(bufsiz);
    if (buf == NULL) {
        perror("malloc failed");
        png_image_free(&img);
        return EXIT_FAILURE;
    }

    if (!png_image_finish_read(&img, NULL, buf, 0, NULL)) {
        perror("failed to write to buffer");
        png_image_free(&img);
        free(buf);
        return EXIT_FAILURE;
    }

    size_t ox = bx;
    size_t oy = by;

    if (bx >= SURFACE_W)
        ox = (SURFACE_W > img.width) ? (SURFACE_W - img.width) : 0;
    if (by >= SURFACE_H)
        oy = (SURFACE_H > img.height) ? (SURFACE_H - img.height) : 0;

    for (size_t y = 0; y < img.height; y++) {
        size_t sy = flip_y ? (img.height - 1 - y) : y;
        size_t py = oy + sy;
        if (py >= SURFACE_H) 
            continue;

        uint8_t *src_row = buf + y * img.width * 4;

        for (size_t x = 0; x < img.width; x++) {
            size_t sx = flip_x ? (img.width - 1 - x) : x;
            size_t px = ox + sx;
            if (px >= SURFACE_W) 
                continue;

            uint32_t a = src_row[x * 4];
            uint32_t r = src_row[x * 4 + 1];
            uint32_t g = src_row[x * 4 + 2];
            uint32_t b = src_row[x * 4 + 3];

            uint32_t pr = (r * a + 127) / 255;
            uint32_t pg = (g * a + 127) / 255;
            uint32_t pb = (b * a + 127) / 255;

            pixels[py * SURFACE_W + px] = (0 << 24) | (pr << 16) | (pg << 8) | pb;
            master[py * SURFACE_W + px] = (a << 24) | (r << 16) | (g << 8) | b;
        }
    }
    
    png_image_free(&img);
    return EXIT_SUCCESS;
}

int trumpet_load(state_t *s, char *assets_path, char trumpet) {
    char corner_path[256];
    char title_path[256];

    sprintf(corner_path, "%s/corner%c.png", assets_path, trumpet);
    sprintf(title_path, "%s/title%c.png", assets_path, trumpet);

    fflush(stdout);
    printf("%s", corner_path);
    fflush(stdout);

    trumpet_png_load(s->pixels_shm, s->master_argb, 0, 0, 1, 1, corner_path);
    trumpet_png_load(s->pixels_shm, s->master_argb, SURFACE_W, 0, 0, 0, 
                     title_path);
    trumpet_png_load(s->pixels_shm, s->master_argb, 0, SURFACE_H, 1, 0, 
                     corner_path);
    trumpet_png_load(s->pixels_shm, s->master_argb, SURFACE_W, SURFACE_H, 0, 0, 
                     corner_path);

    return EXIT_SUCCESS;
}
