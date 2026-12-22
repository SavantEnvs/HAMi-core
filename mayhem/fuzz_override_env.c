/* Fuzzes the /overrideEnv KEY=VALUE file reader, load_env_from_file(), then reads the
 * limit variables it may have set through get_limit_from_env(). The environment is
 * cleared before every input so a result depends only on that input. */
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "multiprocess/multiprocess_memory_limit.h"

static char path[4096];

int LLVMFuzzerInitialize(int *argc, char ***argv) {
    (void)argc; (void)argv;
    setenv("LIBCUDA_LOG_LEVEL", "0", 1);
    log_utils_init();
    const char *tmp = getenv("TMPDIR");
    snprintf(path, sizeof(path), "%s/hami-override-env.%d", tmp ? tmp : "/tmp", (int)getpid());
    return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    FILE *f = fopen(path, "w");
    if (f == NULL) return 0;
    if (size > 0 && fwrite(data, 1, size, f) != size) { fclose(f); return 0; }
    fclose(f);
    clearenv();
    load_env_from_file(path);
    (void)get_limit_from_env("CUDA_DEVICE_MEMORY_LIMIT");
    (void)get_limit_from_env("CUDA_DEVICE_MEMORY_LIMIT_0");
    (void)get_limit_from_env("CUDA_DEVICE_MEMORY_LIMIT_1");
    (void)get_limit_from_env("CUDA_DEVICE_SM_LIMIT");
    (void)get_limit_from_env("CUDA_DEVICE_SM_LIMIT_0");
    unlink(path);
    return 0;
}
