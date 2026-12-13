#include <stdio.h>
#include <stdlib.h>

#include <wayland-client-core.h>
#include <wayland-client-protocol.h>

#include "state.h"
#include "registry.h"

int main() {
    struct state s = {
        .running = 1
    };

    s.display = wl_display_connect(NULL);
    if (!s.display) {
        perror("failed to connect display");
        return EXIT_FAILURE;
    }

    struct wl_registry *registry = wl_display_get_registry(s.display);
    wl_registry_add_listener(registry, &registry_listener, NULL);
    wl_display_roundtrip(s.display);

    wl_display_disconnect(s.display);
    return EXIT_SUCCESS;
}
