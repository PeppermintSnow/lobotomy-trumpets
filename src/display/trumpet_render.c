#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

#include <wayland-client.h>

#include "../app.h"

static uint32_t compute_alpha(int min, int max) {
    static bool first_pass = true;
    static int alpha = 0;
    static int step = 4;

    alpha += step;

    // max; oscillate backward
    if (alpha >= max) {
        alpha = max;
        step = -step;
        first_pass = false;
    }

    // min; oscillate forward
    if (alpha <= min) {
        // first pass; fade-in
        if (first_pass)
            return alpha;
        alpha = min;
        step = -step;
    }

    return alpha;
}

void trumpet_render(state_t *s, size_t pixel_count) {
    uint32_t global_a = compute_alpha(128, 255);

    for (size_t i = 0; i < pixel_count; i++) {
        uint32_t pixel = s->master_argb[i];
        uint32_t raw_a = (pixel >> 24) & 0xFF;

        if (raw_a == 0) {
            s->pixels_shm[i] = 0x00000000;
            continue;
        }

        uint8_t r = (pixel >> 16) & 0xFF;
        uint8_t g = (pixel >> 8) & 0xFF;
        uint8_t b = pixel & 0xFF;

        uint32_t pa = (raw_a * global_a + 127) / 255;
        uint32_t pr = (r * pa + 127) / 255;
        uint32_t pg = (g * pa + 127) / 255;
        uint32_t pb = (b * pa + 127) / 255;

        s->pixels_shm[i] = (pa << 24) | (pr << 16) | (pg << 8) | pb;
    }

    wl_surface_attach(s->surface, s->buffer, 0, 0);
    wl_surface_damage_buffer(s->surface, 0, 0, SURFACE_W, SURFACE_H);
    wl_surface_commit(s->surface);
    wl_display_flush(s->display);
}
