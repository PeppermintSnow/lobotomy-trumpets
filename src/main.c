#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wayland-client-core.h>
#include <wayland-client-protocol.h>
#include "wlr-layer-shell-unstable-v1-client.h"

static struct wl_display *display;
static struct wl_compositor *compositor = NULL;
static struct zwlr_layer_shell_v1 *layer_shell = NULL;
static char running = 1;

static void registry_add_object(void *data, struct wl_registry *registry, 
                                uint32_t name, const char *interface,
                                uint32_t version) {
    if (!strcmp(interface, wl_compositor_interface.name))
        compositor = wl_registry_bind(registry, name, &wl_compositor_interface,
                                      version < 6 ? version : 6);

    if (!strcmp(interface, zwlr_layer_shell_v1_interface.name))
        layer_shell = wl_registry_bind(registry, name, 
                                       &zwlr_layer_shell_v1_interface,
                                      version < 5 ? version : 5);
}

static void registry_remove_object(void *data, struct wl_registry *registry, 
                                   uint32_t name) {}

static struct wl_registry_listener registry_listener = {
    &registry_add_object,
    &registry_remove_object
};

int main() {
    display = wl_display_connect(NULL);
    if (!display) {
        perror("failed to connect display");
        return EXIT_FAILURE;
    }

    struct wl_registry *registry = wl_display_get_registry(display);
    wl_registry_add_listener(registry, &registry_listener, NULL);
    wl_display_roundtrip(display);


    wl_display_disconnect(display);
    return EXIT_SUCCESS;
}
