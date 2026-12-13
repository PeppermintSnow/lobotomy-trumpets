#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>

#include <unistd.h>
#include <wayland-client-core.h>
#include <wayland-client-protocol.h>

#include "shm.h"
#include "state.h"
#include "registry.h"
#include "wlr-layer-shell-unstable-v1-client.h"

#define WIDTH 1920
#define HEIGHT 1080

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
    wl_registry_add_listener(registry, &registry_listener, &s);
    wl_display_roundtrip(s.display);

    if (!s.compositor || !s.layer_shell || !s.shm) {
        perror("missing required globals");
        goto fail_globals;
    }

    size_t pool_size = (WIDTH * 4) * HEIGHT;
    int shm_fd = allocate_shm_file(pool_size);
    if (shm_fd < 0) {
        perror("failed to allocate shm file");
        goto fail_globals;
    }
    
    uint8_t *pool_data = mmap(NULL, pool_size, PROT_READ | PROT_WRITE, 
                             MAP_SHARED, shm_fd, 0);
    if (pool_data == MAP_FAILED) {
        perror("failed to map pool data");
        goto fail_pool_data;
    }
    
    struct wl_shm_pool *pool = wl_shm_create_pool(s.shm, shm_fd, pool_size);
    close(shm_fd);

    // cleanup
    wl_registry_destroy(registry);
    wl_compositor_destroy(s.compositor);
    zwlr_layer_shell_v1_destroy(s.layer_shell);
    munmap(pool_data, pool_size);
    wl_shm_destroy(s.shm);

    wl_display_disconnect(s.display);
    return EXIT_SUCCESS;

fail_pool_data:
    close(shm_fd);
fail_globals:
    if (registry) wl_registry_destroy(registry);
    if (s.compositor) wl_compositor_destroy(s.compositor);
    if (s.layer_shell) zwlr_layer_shell_v1_destroy(s.layer_shell);
    if (s.shm) wl_shm_destroy(s.shm);

    wl_display_disconnect(s.display);
    return EXIT_FAILURE;
}
