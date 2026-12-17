#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>

#include <wayland-client-core.h>
#include <wayland-client-protocol.h>
#include "wlr-layer-shell-unstable-v1-client.h"

#include "audio/audio.h"
#include "app.h"
#include "display/png_read.h"
#include "display/render.h"

#define STRIDE SURFACE_W * 4

int main() {
    struct state s = {0};

    app_init(&s);

    png_read(s.pixels_shm, s.master_argb, 0, 0, 1, 1, "./assets/corner1.png");
    png_read(s.pixels_shm, s.master_argb, SURFACE_W, 0, 0, 0,
             "./assets/title1.png");
    png_read(s.pixels_shm, s.master_argb, 0, SURFACE_H, 1, 0, 
             "./assets/corner1.png");
    png_read(s.pixels_shm, s.master_argb, SURFACE_W, SURFACE_H, 0, 0,
             "./assets/corner1.png");

    // audio
    pthread_t thread_audio;
    pthread_create(&thread_audio, NULL, play_trumpet, "./assets/trumpet1.wav");

    // loop
    while (1) {
        render_trumpet(s.pixels_shm, s.master_argb, 1920 * 1080);
        wl_surface_attach(s.surface, s.buffer, 0, 0);
        wl_surface_damage_buffer(s.surface, 0, 0, 1920, 1080);
        wl_surface_commit(s.surface);
        wl_display_flush(s.display);

        if (wl_display_flush(s.display) == -1)
            break;

        usleep(16666);
    }
    pthread_join(thread_audio, NULL);

    // cleanup
    wl_registry_destroy(s.registry);
    wl_compositor_destroy(s.compositor);
    zwlr_layer_shell_v1_destroy(s.layer_shell);
    wl_shm_destroy(s.shm);

    wl_display_disconnect(s.display);
    return EXIT_SUCCESS;
}
