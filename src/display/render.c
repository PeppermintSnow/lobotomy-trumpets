#include <stddef.h>
#include <stdint.h>
#include <time.h>

static uint32_t compute_alpha(int min, int max) {
    static int alpha = 0;
    static int step = 4;

    alpha += step;

    if (alpha >= max) {
        alpha = max;
        step = -step;
    } else if (alpha <= min) {
        alpha = min;
        step = -step;
    }

    return alpha;
}

void render_trumpet(uint32_t *pixels, uint32_t *master, size_t pixel_count) {
    uint32_t global_a = compute_alpha(0, 255);

    for (size_t i = 0; i < pixel_count; i++) {
        uint32_t pixel = master[i];
        uint32_t raw_a = (pixel >> 24) & 0xFF;

        if (raw_a == 0) {
            pixels[i] = 0x00000000;
            continue;
        }

        uint8_t r = (pixel >> 16) & 0xFF;
        uint8_t g = (pixel >> 8) & 0xFF;
        uint8_t b = pixel & 0xFF;

        uint32_t pa = (raw_a * global_a + 127) / 255;
        uint32_t pr = (r * pa + 127) / 255;
        uint32_t pg = (g * pa + 127) / 255;
        uint32_t pb = (b * pa + 127) / 255;

        pixels[i] = (pa << 24) | (pr << 16) | (pg << 8) | pb;
    }
}
