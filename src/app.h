#ifndef LCORP_TRUMPETS_APP_H 
#define LCORP_TRUMPETS_APP_H

// shared app state; global constants

#include <wayland-client.h>

#include "wlr-layer-shell-unstable-v1-client.h"

#define SURFACE_W 1920
#define SURFACE_H 1080

struct state {
    struct wl_display *display;
    struct wl_compositor *compositor;
    struct wl_surface *surface;
    struct zwlr_layer_shell_v1 *layer_shell;
    struct zwlr_layer_surface_v1 *layer_surface;
    struct wl_shm *shm;
    char configured;
};

#endif
