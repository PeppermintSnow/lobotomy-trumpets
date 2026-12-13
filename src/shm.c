#define _GNU_SOURCE

#include <stddef.h>
#include <sys/mman.h>
#include <unistd.h>

int allocate_shm_file(size_t size) {
    int fd = memfd_create("lobotomy_trumpets_overlay", MFD_CLOEXEC);
    if (fd < 0)
        return -1;

    if (ftruncate(fd, size) < 0) {
        close(fd);
        return -1;
    }

    return fd;
}
