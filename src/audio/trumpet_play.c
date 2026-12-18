#include <alsa/asoundlib.h>
#include <stdio.h>
#include <stdlib.h>

#include "trumpet_play.h"

void *trumpet_play(void *arg) {
    const char *path = arg;

    snd_pcm_t *handle;
    snd_pcm_sframes_t frames;

    FILE *fptr = fopen(path, "rb");
    if (!fptr) {
        perror("failed to open wav file");
        exit(EXIT_FAILURE);
    }

    unsigned char buffer[8192];
    size_t bytes_read = 0;

    if (snd_pcm_open(&handle, "default", SND_PCM_STREAM_PLAYBACK, 0) < 0) {
        fclose(fptr);
        perror("error opening playback stream");
        exit(EXIT_FAILURE);
    }

    snd_pcm_set_params(handle, SND_PCM_FORMAT_S16_LE, 
                       SND_PCM_ACCESS_RW_INTERLEAVED, 2, 44100, 1, 500000);

    fseek(fptr, 44, SEEK_SET);

    while ((bytes_read = fread(buffer, 1, sizeof(buffer), fptr))) {
        snd_pcm_sframes_t total = bytes_read / 4;
        snd_pcm_sframes_t written = 0;

        while (written < total) {
            frames = snd_pcm_writei(handle, buffer + (written * 4), total - written);
            if (frames < 0)
                frames = snd_pcm_recover(handle, frames, 0);
            if (frames < 0) 
                break;
            written += frames;
        }
    }

    fclose(fptr);
    snd_pcm_drain(handle);
    snd_pcm_close(handle);
    return EXIT_SUCCESS;
}
