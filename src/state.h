#ifndef STATE_H
#define STATE_H

#include <wayland-client.h>
#include "wlr-layer-shell-unstable-v1-client.h"

struct state {
    struct wl_display *display;
    struct wl_compositor *compositor;
    struct zwlr_layer_shell_v1 *layer_shell;
    struct wl_shm *shm;
    char running;
};

#endif
