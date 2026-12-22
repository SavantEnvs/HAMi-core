/* Fuzzes the limit grammar behind CUDA_DEVICE_MEMORY_LIMIT[_n] / CUDA_DEVICE_SM_LIMIT[_n]
 * through the library's own reader, get_limit_from_env(). The first byte picks which
 * variable is read; the rest is its value. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "multiprocess/multiprocess_memory_limit.h"

static const char *const names[] = {
    "CUDA_DEVICE_MEMORY_LIMIT", "CUDA_DEVICE_MEMORY_LIMIT_0",
    "CUDA_DEVICE_SM_LIMIT",     "CUDA_DEVICE_SM_LIMIT_0",
};

int LLVMFuzzerInitialize(int *argc, char ***argv) {
    (void)argc; (void)argv;
    setenv("LIBCUDA_LOG_LEVEL", "0", 1);
    log_utils_init();
    return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 1) return -1;
    const char *name = names[data[0] % 4];
    char *value = malloc(size);
    if (value == NULL) return 0;
    memcpy(value, data + 1, size - 1);
    value[size - 1] = '\0';
    setenv(name, value, 1);
    (void)get_limit_from_env(name);
    unsetenv(name);
    free(value);
    return 0;
}
