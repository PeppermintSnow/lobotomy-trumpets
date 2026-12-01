#include <stdio.h>
#include <stdlib.h>
#include <wayland-client-core.h>
#include <wayland-client.h>

int main() {
    struct wl_display *display = wl_display_connect(NULL);
    if (!display) {
        perror("failed to connect to wayland");
        exit(EXIT_FAILURE);
    }

    printf("Connected");

    wl_display_disconnect(display);
    return 0;
}
