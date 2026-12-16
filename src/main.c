#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include <wayland-client-core.h>
#include <wayland-client-protocol.h>
#include "wlr-layer-shell-unstable-v1-client.h"

#include "audio.h"
#include "dimensions.h"
#include "layer_surface.h"
#include "png_read.h"
#include "shm.h"
#include "state.h"
#include "registry.h"
#include "render.h"

#define STRIDE SURFACE_W * 4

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
    size_t pool_size = STRIDE * SURFACE_H;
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
    
    size_t idx = 0;
    size_t offset = SURFACE_H * STRIDE * idx;
    struct wl_buffer *buffer = wl_shm_pool_create_buffer(pool, offset, SURFACE_W,
            SURFACE_H, STRIDE,
            WL_SHM_FORMAT_ARGB8888);
    uint32_t *pixels = (uint32_t *)&pool_data[offset];
    uint32_t *master = malloc(SURFACE_W * SURFACE_H * sizeof(uint32_t));

    png_read(pixels, master, 0, 0, 1, 1, "./assets/corner1.png");
    png_read(pixels, master, SURFACE_W, 0, 0, 0, "./assets/title1.png");
    png_read(pixels, master, 0, SURFACE_H, 1, 0, "./assets/corner1.png");
    png_read(pixels, master, SURFACE_W, SURFACE_H, 0, 0, "./assets/corner1.png");

    // surface
    s.surface = wl_compositor_create_surface(s.compositor);
    s.layer_surface = 
        zwlr_layer_shell_v1_get_layer_surface(s.layer_shell, s.surface, NULL,
                                              ZWLR_LAYER_SHELL_V1_LAYER_OVERLAY,
                                              "lobotomy_trumpets");
    zwlr_layer_surface_v1_add_listener(s.layer_surface, &layer_surface_listener,
                                       &s);
    zwlr_layer_surface_v1_set_size(s.layer_surface, SURFACE_W, SURFACE_H);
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
    wl_surface_damage_buffer(s.surface, 0, 0, SURFACE_W, SURFACE_H);
    wl_surface_commit(s.surface);

    // audio
    pthread_t thread_audio;
    pthread_create(&thread_audio, NULL, play_trumpet, "./assets/trumpet1.wav");

    // loop
    while (s.running) {
        render_trumpet(pixels, master, 1920 * 1080);
        wl_surface_attach(s.surface, buffer, 0, 0);
        wl_surface_damage_buffer(s.surface, 0, 0, 1920, 1080);
        wl_surface_commit(s.surface);
        wl_display_flush(s.display);

        if (wl_display_flush(s.display) == -1)
            break;

        usleep(16666);
    }
    pthread_join(thread_audio, NULL);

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
