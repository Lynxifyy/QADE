#include <android/log.h>
#include <dlfcn.h>
#include <pthread.h>
#include <unistd.h>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "JadeBedrock", __VA_ARGS__)

namespace jade::hooks {
void InstallHooks(void* minecraftLibHandle);
}

static void* InitThread(void*) {
    void* handle = nullptr;
    for (int i = 0; i < 120; ++i) {
        handle = dlopen("libminecraftpe.so", RTLD_NOLOAD);
        if (handle) break;
        usleep(50000);
    }
    if (handle) {
        LOGI("Loaded Jade Bedrock native .so mod.");
        jade::hooks::InstallHooks(handle);
    } else {
        LOGI("Timed out waiting for libminecraftpe.so");
    }
    return nullptr;
}

__attribute__((constructor))
static void OnModLoad() {
    pthread_t tid{};
    pthread_create(&tid, nullptr, InitThread, nullptr);
    pthread_detach(tid);
}
