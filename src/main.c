#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>

#include <wayland-client-core.h>
#include <wayland-client-protocol.h>

#include "audio/trumpet_play.h"
#include "app.h"
#include "display/trumpet_load.h"
#include "display/trumpet_render.h"
#include "wayland/frame_callback.h"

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

    // load display assets
    trumpet_load(&s, trumpet_assets, trumpet_level);

    // audio
    char audio_path[256];
    sprintf(audio_path, "%s/trumpet%c.wav", trumpet_assets, trumpet_level);

    pthread_t thread_audio;
    pthread_create(&thread_audio, NULL, trumpet_play, audio_path);

    // render frame callback
    trumpet_render(&s, SURFACE_W * SURFACE_H);
    wl_surface_attach(s.surface, s.buffer, 0, 0);
    wl_surface_damage_buffer(s.surface, 0, 0, SURFACE_W, SURFACE_H);

    struct wl_callback *cb_next = wl_surface_frame(s.surface);
    wl_callback_add_listener(cb_next, &frame_callback_listener, &s);

    wl_surface_commit(s.surface);

    // loop
    while (s.running)
        if (wl_display_dispatch(s.display) < 0)
            break;

    pthread_join(thread_audio, NULL);

    // cleanup
    app_free(&s);
    return EXIT_SUCCESS;
}
