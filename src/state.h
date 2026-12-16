#ifndef LCORP_TRUMPETS_STATE_H
#define LCORP_TRUMPETS_STATE_H

#include <wayland-client.h>

#include "wlr-layer-shell-unstable-v1-client.h"

struct state {
    struct wl_display *display;
    struct wl_compositor *compositor;
    struct wl_surface *surface;
    struct zwlr_layer_shell_v1 *layer_shell;
    struct zwlr_layer_surface_v1 *layer_surface;
    struct wl_shm *shm;
    char running;
    char configured;
};

#endif
