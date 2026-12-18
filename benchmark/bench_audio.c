#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <time.h>
#include <unistd.h>

#include "../src/audio/trumpet_play.h"

inline static uint64_t now_ns() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1e+9 + ts.tv_nsec;
}

inline static double ru_to_ms(uint64_t s, uint64_t us) {
    return s * 1e3 + us / 1e3;
}

static uint32_t vmrss_get() {
    FILE *fptr = fopen("/proc/self/status", "r");
    if (!fptr) {
        perror("failed to open status file");
        exit(EXIT_FAILURE);
    }

    uint32_t size = 0;
    char line[128];
    while (fgets(line, sizeof(line), fptr))
        if (sscanf(line, "VmRSS:\t%d kB", &size))
            break;

    fclose(fptr);

    return size;
}

int main() {
    int sleep_ms = 30000;
    pthread_t th;

    uint64_t t_start = now_ns();
    pthread_create(&th, NULL, trumpet_play, "./assets/trumpet1.wav");
    sleep(sleep_ms / 1e+3);
    pthread_cancel(th);
    uint64_t t_end = now_ns();

    uint64_t vmrss = vmrss_get();
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) != 0)
        perror("failed to get rusage");
            
    double total_wall_ms = (t_end - t_start) / 1e+6;
    double elapsed_ms = total_wall_ms - sleep_ms;

    double user_ms = ru_to_ms(ru.ru_utime.tv_sec, ru.ru_utime.tv_usec);
    double sys_ms = ru_to_ms(ru.ru_stime.tv_sec, ru.ru_stime.tv_usec);
    double cpu_ms = user_ms + sys_ms;

    double cpu_pct_wall = cpu_ms / total_wall_ms * 100;

    printf("Overhead Time: %.2f ms (total wall: %.2f ms)\n", elapsed_ms,
            total_wall_ms);
    printf("CPU Time: %.2f ms (user %.2f ms, sys %.2f ms)\n", cpu_ms, user_ms,
            sys_ms);
    printf("Total CPU Usage: %.2f%%\n", cpu_pct_wall);
    printf("Max RSS: %ld kB\n", ru.ru_maxrss);
    printf("VmRSS: %ld kB\n", vmrss);

    return EXIT_SUCCESS;
}
