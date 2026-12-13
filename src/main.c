#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include <wayland-client-core.h>
#include <wayland-client-protocol.h>
#include "wlr-layer-shell-unstable-v1-client.h"

#include "layer_surface.h"
#include "shm.h"
#include "state.h"
#include "registry.h"

#define WIDTH 1920
#define HEIGHT 1080
#define STRIDE WIDTH * 4

int main() {
    struct state s = {
        .running = 1,
        .configured = 0
    };

    s.display = wl_display_connect(NULL);
    if (!s.display) {
        perror("failed to connect display");
        return EXIT_FAILURE;
    }

    // globals
    struct wl_registry *registry = wl_display_get_registry(s.display);
    wl_registry_add_listener(registry, &registry_listener, &s);
    wl_display_roundtrip(s.display);

    if (!s.compositor || !s.layer_shell || !s.shm) {
        perror("missing required globals");
        goto fail_globals;
    }

    // shm
    size_t pool_size = STRIDE * HEIGHT;
    int shm_fd = allocate_shm_file(pool_size);
    if (shm_fd < 0) {
        perror("failed to allocate shm file");
        goto fail_globals;
    }
    
    uint8_t *pool_data = mmap(NULL, pool_size, PROT_READ | PROT_WRITE, 
                              MAP_SHARED, shm_fd, 0);
    if (pool_data == MAP_FAILED) {
        perror("failed to map pool data");
        goto fail_pool_data;
    }
    
    struct wl_shm_pool *pool = wl_shm_create_pool(s.shm, shm_fd, pool_size);
    close(shm_fd);
    
    // tmp
    size_t idx = 0;
    size_t offset = HEIGHT * STRIDE * idx;
    struct wl_buffer *buffer = wl_shm_pool_create_buffer(pool, offset, WIDTH,
            HEIGHT, STRIDE,
            WL_SHM_FORMAT_ARGB8888);
    uint32_t *pixels = (uint32_t *)&pool_data[offset];

    size_t img_w = 128;
    size_t img_h = 128;

    size_t margin = 16;
    size_t corners[4][2] = {
        { margin, margin },                                 // top-left
        { WIDTH - img_w - margin, margin },                 // top-right
        { margin, HEIGHT - img_h - margin },                // bottom-left
        { WIDTH - img_w - margin, HEIGHT - img_h - margin}  // bottom-right
    };

    for (size_t c = 0; c < 4; c++) {
        size_t base_x = corners[c][0];
        size_t base_y = corners[c][1];

        for (size_t y = 0; y < img_h; y++) {
            for (size_t x = 0; x < img_w; x++) {
                size_t px = base_x + x;
                size_t py = base_y + y;

                if (px < WIDTH && py < HEIGHT)
                    pixels[py * WIDTH + px] = 0x8000FF00;
            }
        }
    }
    // end tmp

    // surface
    s.surface = wl_compositor_create_surface(s.compositor);
    s.layer_surface = 
        zwlr_layer_shell_v1_get_layer_surface(s.layer_shell, s.surface, NULL,
                                              ZWLR_LAYER_SHELL_V1_LAYER_OVERLAY,
                                              "lobotomy_trumpets");
    zwlr_layer_surface_v1_add_listener(s.layer_surface, &layer_surface_listener,
                                       &s);
    zwlr_layer_surface_v1_set_size(s.layer_surface, WIDTH, HEIGHT);
    zwlr_layer_surface_v1_set_keyboard_interactivity(
            s.layer_surface, ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_NONE);

    struct wl_region *empty_region = wl_compositor_create_region(s.compositor);
    if (empty_region) {
        wl_surface_set_input_region(s.surface, empty_region);
        wl_region_destroy(empty_region);
    }

    // commit
    wl_surface_commit(s.surface);
    while (!s.configured && wl_display_roundtrip(s.display) != 1) {}

    wl_surface_attach(s.surface, buffer, 0, 0);
    wl_surface_damage_buffer(s.surface, 0, 0, WIDTH, HEIGHT);
    wl_surface_commit(s.surface);

    while (s.running && wl_display_dispatch(s.display) != 1) {}

    // cleanup
    wl_registry_destroy(registry);
    wl_compositor_destroy(s.compositor);
    zwlr_layer_shell_v1_destroy(s.layer_shell);
    munmap(pool_data, pool_size);
    wl_shm_destroy(s.shm);

    wl_display_disconnect(s.display);
    return EXIT_SUCCESS;

fail_pool_data:
    close(shm_fd);
fail_globals:
    if (registry) wl_registry_destroy(registry);
    if (s.compositor) wl_compositor_destroy(s.compositor);
    if (s.layer_shell) zwlr_layer_shell_v1_destroy(s.layer_shell);
    if (s.shm) wl_shm_destroy(s.shm);

    wl_display_disconnect(s.display);
    return EXIT_FAILURE;
}
