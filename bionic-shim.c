/* Minimal glibc-compatibility shim for building Blood's compiler on bionic (API 28). */
#include <dlfcn.h>
#include <errno.h>
#include <link.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <unistd.h>

#ifndef __NR_memfd_create
#define __NR_memfd_create 279
#endif
#ifndef __NR_copy_file_range
#define __NR_copy_file_range 285
#endif

int memfd_create(const char *name, unsigned int flags) {
    return (int)syscall(__NR_memfd_create, name, flags);
}

ssize_t copy_file_range(int fd_in, int64_t *off_in, int fd_out, int64_t *off_out,
                        size_t len, unsigned int flags) {
    return (ssize_t)syscall(__NR_copy_file_range, fd_in, off_in, fd_out, off_out, len, flags);
}

int getloadavg(double loadavg[], int nelem) {
    FILE *f = fopen("/proc/loadavg", "r");
    if (!f) return -1;
    double a[3] = {0, 0, 0};
    int n = fscanf(f, "%lf %lf %lf", &a[0], &a[1], &a[2]);
    fclose(f);
    if (n <= 0) return -1;
    if (nelem > n) nelem = n;
    for (int i = 0; i < nelem; i++) loadavg[i] = a[i];
    return nelem;
}

#define RTLD_DI_LINKMAP 2
struct shim_link_map {
    uint64_t l_addr;
    char *l_name;
    void *l_ld;
    struct shim_link_map *l_next;
    struct shim_link_map *l_prev;
};

struct shim_handle { void *handle; char *name; };
static struct shim_handle g_handles[128];
static int g_count = 0;
static void *(*real_dlopen)(const char *, int) = 0;

void *dlopen(const char *filename, int flags) {
    if (!real_dlopen) real_dlopen = (void *(*)(const char *, int))dlsym(RTLD_NEXT, "dlopen");
    void *h = real_dlopen(filename, flags);
    if (h && filename && g_count < 128) {
        g_handles[g_count].handle = h;
        g_handles[g_count].name = strdup(filename);
        g_count++;
    }
    return h;
}

int dlinfo(void *handle, int request, void *info) {
    if (request != RTLD_DI_LINKMAP || !info) { errno = EINVAL; return -1; }
    for (int i = 0; i < g_count; i++) {
        if (g_handles[i].handle == handle) {
            static struct shim_link_map map;
            memset(&map, 0, sizeof(map));
            map.l_name = g_handles[i].name;
            *(struct shim_link_map **)info = &map;
            return 0;
        }
    }
    errno = EINVAL;
    return -1;
}
