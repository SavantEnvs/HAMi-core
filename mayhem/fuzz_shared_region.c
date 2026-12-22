/* Fuzzes the shared-region cache file (CUDA_DEVICE_MEMORY_SHARED_CACHE), the one binary-format
 * input, which a co-tenant sharing the mount can write. Each input becomes the file's leading
 * bytes; try_create_shrreg() (the library's own mmap + validate + init path) maps it, then the
 * read accessors walk the limits and the process slot table.
 *
 * State between inputs: the library initializes once per process (pthread_once), so
 * LLVMFuzzerInitialize runs that once on an empty file. try_create_shrreg() is re-entrant by
 * design (a fork child re-enters it): it unmaps the old region and closes the old fd, and the
 * file is rewritten in place (same inode, truncated), so the fd is released each time and no
 * mapping carries over. The cached my_slot pointer (set during the one-time init, into the first
 * mapping) is never used by the read accessors, and an atexit hook registered after the
 * library's own runs first and _exit()s, so the library's exit handler never walks it.
 *
 * The semaphore fields of each input are overwritten with a freshly sem_init'd state: a zeroed
 * sem in a magic-valid file makes lock_shrreg spin in sem_timedwait (10s per try), which swamped
 * the run (~43 execs/s, 91 edges) and hid the parser. That hang and the unlock_shrreg sem_post
 * abort are already reported (run 1); this keeps the fuzzer on the field parsing. */
#define _GNU_SOURCE
#include <semaphore.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "multiprocess/multiprocess_memory_limit.h"

void try_create_shrreg(void);  /* not in any header */

static char path[4096];

static void bye(void) {
    unlink(path);
    _exit(0);  /* skip the library's exit handler: it would use the stale my_slot */
}

/* overwrite the two semaphores in the input with valid, unlocked ones */
static void fix_sems(uint8_t *buf, size_t size) {
    static shared_region_t tmpl;
    static int ready;
    if (!ready) {
        sem_init(&tmpl.sem, 1, 1);
        sem_init(&tmpl.sem_postinit, 1, 1);
        ready = 1;
    }
    if (size >= offsetof(shared_region_t, sem) + sizeof(sem_t))
        memcpy(buf + offsetof(shared_region_t, sem), &tmpl.sem, sizeof(sem_t));
    if (size >= offsetof(shared_region_t, sem_postinit) + sizeof(sem_t))
        memcpy(buf + offsetof(shared_region_t, sem_postinit), &tmpl.sem_postinit, sizeof(sem_t));
}

int LLVMFuzzerInitialize(int *argc, char ***argv) {
    (void)argc; (void)argv;
    setenv("LIBCUDA_LOG_LEVEL", "0", 1);
    log_utils_init();
    const char *tmp = getenv("TMPDIR");
    snprintf(path, sizeof(path), "%s/hami-shrreg.%d", tmp ? tmp : "/tmp", (int)getpid());
    setenv(MULTIPROCESS_SHARED_REGION_CACHE_ENV, path, 1);
    /* the one-time library init, on an empty (freshly initialized) region */
    FILE *f = fopen(path, "w");
    if (f == NULL) return 1;
    fclose(f);
    (void)get_current_device_memory_limit(0);
    atexit(bye);
    return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    FILE *f = fopen(path, "w");  /* same inode, truncated */
    if (f == NULL) return 0;
    uint8_t *buf = malloc(size ? size : 1);
    if (buf == NULL) { fclose(f); return 0; }
    memcpy(buf, data, size);
    fix_sems(buf, size);
    if (size > 0 && fwrite(buf, 1, size, f) != size) { free(buf); fclose(f); return 0; }
    free(buf);
    fclose(f);
    try_create_shrreg();
    for (int dev = 0; dev < CUDA_DEVICE_MAX_COUNT; dev++) {
        (void)get_current_device_memory_limit(dev);
        (void)get_current_device_sm_limit(dev);
    }
    uint64_t self;
    (void)get_current_device_memory_usage(0);
    (void)get_current_device_memory_usage_with_self(1, &self);
    return 0;
}
