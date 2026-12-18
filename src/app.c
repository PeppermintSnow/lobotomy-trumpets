#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>
#include <wayland-client-protocol.h>

#include "app.h"
#include "wayland/layer_surface.h"
#include "wayland/registry.h"
#include "wayland/shm.h"
#include "wlr-layer-shell-unstable-v1-client.h"

void app_init(state_t *s) {
    s->running = true;

    s->display = wl_display_connect(NULL);
    if (!s->display) {
        perror("failed to connect display");
        goto error;
    }

    // globals
    s->registry = wl_display_get_registry(s->display);
    wl_registry_add_listener(s->registry, &registry_listener, s);
    wl_display_roundtrip(s->display);

    if (!s->compositor || !s->layer_shell || !s->shm) {
        perror("missing required globals");
        goto error;
    }

    // shm
    s->pool_size = SURFACE_W * SURFACE_H * 4;
    int shm_fd = allocate_shm_file(s->pool_size);
    if (shm_fd < 0) {
        perror("failed to allocate shm file");
        goto error;
    }
    
    s->pool_data = mmap(NULL, s->pool_size, PROT_READ | PROT_WRITE, 
                        MAP_SHARED, shm_fd, 0);
    if (s->pool_data == MAP_FAILED) {
        perror("failed to map pool data");
        goto error;
    }
    
    s->pool = wl_shm_create_pool(s->shm, shm_fd, s->pool_size);
    close(shm_fd);
    
    size_t idx = 0;
    size_t offset = SURFACE_H * SURFACE_W * 4 * idx;
    s->buffer = wl_shm_pool_create_buffer(s->pool, offset, SURFACE_W, 
                                         SURFACE_H, SURFACE_STRIDE, 
                                         WL_SHM_FORMAT_ARGB8888);
    s->shm_pixels = (uint32_t *)((uint8_t *)s->pool_data + offset);
    s->master_argb = malloc(SURFACE_W * SURFACE_H * sizeof(uint32_t));

    // surface
    s->surface = wl_compositor_create_surface(s->compositor);
    s->layer_surface = 
        zwlr_layer_shell_v1_get_layer_surface(s->layer_shell, s->surface, NULL,
                                              ZWLR_LAYER_SHELL_V1_LAYER_OVERLAY,
                                              "lobotomy_trumpets");
    zwlr_layer_surface_v1_add_listener(s->layer_surface, &layer_surface_listener,
                                       s);
    zwlr_layer_surface_v1_set_size(s->layer_surface, SURFACE_W, SURFACE_H);
    zwlr_layer_surface_v1_set_keyboard_interactivity(
        s->layer_surface, 
        ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_NONE
    );

    struct wl_region *empty_region = wl_compositor_create_region(s->compositor);
    if (empty_region) {
        wl_surface_set_input_region(s->surface, empty_region);
        wl_region_destroy(empty_region);
    }

    // commit and configure
    wl_surface_commit(s->surface);
    while (!s->configured)
        if (wl_display_roundtrip(s->display) < 0)
            break;

    return;

error:
    app_free(s);
    exit(EXIT_FAILURE);
}

void app_free(state_t *s) {
    s->running = false;

    if (s->layer_surface)
        zwlr_layer_surface_v1_destroy(s->layer_surface);
    if (s->surface)
        wl_surface_destroy(s->surface);
    if (s->master_argb)
        free(s->master_argb);
    if (s->buffer)
        wl_buffer_destroy(s->buffer);
    if (s->pool)
        wl_shm_pool_destroy(s->pool);
    if (s->pool_data && s->pool_data != MAP_FAILED)
        munmap(s->pool_data, s->pool_size);
    if (s->registry)
        wl_registry_destroy(s->registry);
    if (s->shm)
        wl_shm_destroy(s->shm);
    if (s->layer_shell) 
        zwlr_layer_shell_v1_destroy(s->layer_shell);
    if (s->compositor)
        wl_compositor_destroy(s->compositor);
    if (s->display)
        wl_display_disconnect(s->display);
}
