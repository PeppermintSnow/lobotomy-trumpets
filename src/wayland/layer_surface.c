#include <stdbool.h>

#include "wlr-layer-shell-unstable-v1-client.h"

#include "../app.h"

static void layer_surface_configure(void *data, 
                                    struct zwlr_layer_surface_v1 *layer_surface,
                                    uint32_t serial, uint32_t width, 
                                    uint32_t height) {
    struct state *s = data;

    zwlr_layer_surface_v1_ack_configure(layer_surface, serial);
    s->configured = true;
}

static void layer_surface_closed(void *data, 
                                 struct zwlr_layer_surface_v1 *zwlr_layer_surface_v1) {}

struct zwlr_layer_surface_v1_listener layer_surface_listener = {
    &layer_surface_configure,
    &layer_surface_closed
};
