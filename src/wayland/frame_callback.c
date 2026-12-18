#include <stdint.h>
#include <wayland-client.h>

#include "../app.h"
#include "../display/trumpet_render.h"
#include "frame_callback.h"

static void on_frame_done(void *data, struct wl_callback *cb, uint32_t time);

struct wl_callback_listener frame_callback_listener = {
    &on_frame_done
};

static void on_frame_done(void *data, struct wl_callback *cb, uint32_t time) {
    struct state *s = data;

    wl_callback_destroy(cb);
    if (!s->running) 
        return;

    trumpet_render(s, SURFACE_W * SURFACE_H);

    wl_surface_attach(s->surface, s->buffer, 0, 0);
    wl_surface_damage_buffer(s->surface, 0, 0, SURFACE_W, SURFACE_H);

    struct wl_callback *cb_next = wl_surface_frame(s->surface);
    wl_callback_add_listener(cb_next, &frame_callback_listener, s);

    wl_surface_commit(s->surface);
}
