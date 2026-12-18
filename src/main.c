#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>

#include <wayland-client-core.h>
#include <wayland-client-protocol.h>

#include "audio/audio.h"
#include "app.h"
#include "display/trumpet_load.h"
#include "display/render.h"

#define STRIDE SURFACE_W * 4

int main() {
    struct state s = {0};

    app_init(&s);

    trumpet_load(&s, "./assets/", '1');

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
    app_free(&s);
    return EXIT_SUCCESS;
}
