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

int main(int argc, char **argv) {
    const char trumpet_level = argc < 2 
        ? '1' 
        : argv[1][0] < '1' || argv[1][0] > '3' 
            ? '1'
            : argv[1][0];
    const char *trumpet_assets = argc < 3
        ? "./assets"
        : argv[2];

    // init
    struct state s = {0};
    app_init(&s);

    // display
    trumpet_load(&s, "./assets/", trumpet_level);

    // audio
    char audio_path[256];
    sprintf(audio_path, "%s/trumpet%c.wav", trumpet_assets, trumpet_level);

    pthread_t thread_audio;
    pthread_create(&thread_audio, NULL, play_trumpet, audio_path);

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
