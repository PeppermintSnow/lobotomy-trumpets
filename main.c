#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wayland-client.h>

struct state {
    struct wl_compositor *compositor;
};

static void registry_handle_global(void *data, struct wl_registry *registry, 
                                   uint32_t name, const char *interface,
                                   uint32_t version) 
{
    struct state *state = data;
    if (strcmp(interface, wl_compositor_interface.name) == 0) {
        state->compositor = wl_registry_bind(registry, name, 
                                             &wl_compositor_interface, 6);
    }
}
static void registry_handle_global_remove(void *data, 
                                          struct wl_registry *registry, 
                                          uint32_t name) {}

static const struct wl_registry_listener registry_listener = {
    .global = registry_handle_global,
    .global_remove = registry_handle_global_remove
};

int main() {
    struct state state = { 0 };

    struct wl_display *display = wl_display_connect(NULL);
    if (!display) {
        perror("failed to connect to wayland");
        exit(EXIT_FAILURE);
    }

    struct wl_registry *registry = wl_display_get_registry(display);
    wl_registry_add_listener(registry, &registry_listener, &state);

    wl_display_roundtrip(display);

    wl_display_disconnect(display);
    return 0;
}
