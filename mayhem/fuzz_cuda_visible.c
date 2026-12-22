/* Fuzzes CUDA_VISIBLE_DEVICES parsing: parse_cuda_visible_env(), via map_cuda_visible_devices() (upstream fix 78fc0d9bdb,
 * a global buffer overflow). The driver's cuDeviceGetCount is a stub that fails, which is
 * the real "driver cannot count" path of need_cuda_virtualize(), so the parse runs. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "include/libcuda_hook.h"
int map_cuda_visible_devices(void);

cuda_entry_t cuda_library_entry[CUDA_ENTRY_END];

static CUresult stub_cuDeviceGetCount(int *count) {
    (void)count;
    return CUDA_ERROR_NOT_INITIALIZED;
}

int LLVMFuzzerInitialize(int *argc, char ***argv) {
    (void)argc; (void)argv;
    setenv("LIBCUDA_LOG_LEVEL", "0", 1);
    log_utils_init();
    cuda_library_entry[CUDA_OVERRIDE_ENUM(cuDeviceGetCount)].fn_ptr = (void *)stub_cuDeviceGetCount;
    return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    char *value = malloc(size + 1);
    if (value == NULL) return 0;
    memcpy(value, data, size);
    value[size] = '\0';
    setenv("CUDA_VISIBLE_DEVICES", value, 1);
    (void)map_cuda_visible_devices();
    unsetenv("CUDA_VISIBLE_DEVICES");
    free(value);
    return 0;
}
