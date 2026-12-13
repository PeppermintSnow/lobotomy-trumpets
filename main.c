#include <asm-generic/errno-base.h>
#include <bits/time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <errno.h>
#include <time.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>

#include <wayland-client.h>

struct state {
    struct wl_compositor *compositor;
    struct wl_shm *shm;
};

static void randname(char *buf) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    long r = ts.tv_nsec;
    for (size_t i =0; i < 6; i++) {
        buf[i] = 'A' + (r&15) + (r&16) * 2;
        r >>= 5;
    }
}

static int create_shm_file() {
    int retries = 100;
    do {
        char name[] = "/wl_shm-XXXXXX";
        randname(name + sizeof(name) - 7);
        retries -= 1;

        int fd = shm_open(name, O_RDWR | O_CREAT | O_EXCL, S_IRWXU);
        if (fd >= 0) {
            shm_unlink(name);
            return fd;
        }
    } while (retries > 0 && errno == EEXIST);
    return -1;
}

int allocate_shm_file(size_t size) {
    int fd = create_shm_file();
    if (fd < 0) 
        return -1;

    int ret;
    do { 
        ret = ftruncate(fd, size);
    } while (ret < 0 && errno == EINTR);

    if (ret < 0) {
        close(fd);
        return -1;
    }

    return fd;
}

static void registry_handle_global(void *data, struct wl_registry *registry, 
                                   uint32_t name, const char *interface,
                                   uint32_t version) 
{
    struct state *state = data;
    if (strcmp(interface, wl_compositor_interface.name) == 0) {
        state->compositor = wl_registry_bind(registry, name, 
                                             &wl_compositor_interface, 6);
    }
    if (strcmp(interface, wl_shm_interface.name) == 0) {
        state->shm = wl_registry_bind(registry, name, 
                                             &wl_shm_interface, 1);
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
