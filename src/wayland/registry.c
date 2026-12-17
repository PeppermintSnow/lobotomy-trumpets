#include <string.h>

#include <wayland-client-protocol.h>
#include <wayland-client.h>

#include "../app.h"
#include "registry.h"

static void registry_add_object(void *data, struct wl_registry *registry, 
                                uint32_t name, const char *interface,
                                uint32_t version) {
    struct state *s = data;

    if (!strcmp(interface, wl_compositor_interface.name))
        s->compositor = wl_registry_bind(registry, name, 
                                         &wl_compositor_interface,
                                         version < 6 ? version : 6);

    if (!strcmp(interface, zwlr_layer_shell_v1_interface.name))
        s->layer_shell = wl_registry_bind(registry, name, 
                                          &zwlr_layer_shell_v1_interface,
                                          version < 4 ? version : 4);

    if (!strcmp(interface, wl_shm_interface.name))
        s->shm = wl_registry_bind(registry, name, &wl_shm_interface,
                                  version < 3 ? version : 3);

}

static void registry_remove_object(void *data, struct wl_registry *registry, 
                                   uint32_t name) {}

const struct wl_registry_listener registry_listener = {
    &registry_add_object,
    &registry_remove_object
};
