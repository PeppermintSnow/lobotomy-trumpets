#ifndef LCORP_TRUMPETS_APP_H 
#define LCORP_TRUMPETS_APP_H

// shared app state; global constants

#include <stdbool.h>
#include <wayland-client.h>

#include "wlr-layer-shell-unstable-v1-client.h"

#define SURFACE_W 1920
#define SURFACE_H 1080
#define SURFACE_STRIDE (SURFACE_W * 4)    // 4 channels per pixel: argb

typedef struct state {
    // wayland primitives
    struct wl_display *display;
    struct wl_compositor *compositor;
    struct wl_registry *registry;
    struct wl_shm_pool *pool;
    struct wl_surface *surface;
    struct zwlr_layer_shell_v1 *layer_shell;
    struct zwlr_layer_surface_v1 *layer_surface;
    struct wl_buffer *buffer;
    struct wl_shm *shm;

    bool running;           // running flag
    bool configured;        // wayland config flag

    // app buffers
    uint8_t *pool_data;     // mapped pool data
    size_t pool_size;       // size of mapped pool data
    uint32_t *shm_pixels;   // 4-channel WxH buffer; premultiplied ARGB
    uint32_t *master_argb;  // WxH constant buffer of source image; raw ARGB
} state_t;

// configures wayland primitives and instantiates buffers;
void app_init(state_t *s);

// frees app variables from memory
void app_free(state_t *s);

#endif
