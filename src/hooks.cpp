#include "jade_hud.hpp"
#include "jade_offsets_1_26_60_4.hpp"
#include <android/log.h>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <link.h>
#include <mutex>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>

#define LOGI(...) ::jade::hooks::WriteJadeLog(__VA_ARGS__)

namespace jade::hooks {

namespace {

std::mutex g_jadeMutex;
std::mutex g_logMutex;
uintptr_t g_lastRenderContext = 0;

FILE* OpenAppFile(const char* filename, const char* mode) {
    static constexpr const char* kDirs[] = {
        "/sdcard/Android/data/com.mojang.minecraftpe/files",
        "/storage/emulated/0/Android/data/com.mojang.minecraftpe/files",
        "/data/local/tmp",
    };
    char path[256];
    for (const char* dir : kDirs) {
        std::snprintf(path, sizeof(path), "%s/%s", dir, filename);
        if (FILE* f = std::fopen(path, mode)) return f;
    }
    return nullptr;
}

void WriteJadeLog(const char* fmt, ...) {
    char buf[512];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    __android_log_print(ANDROID_LOG_INFO, "JadeBedrock", "%s", buf);

    std::lock_guard<std::mutex> lock(g_logMutex);
    if (FILE* f = OpenAppFile("jade_probe.txt", "a")) {
        std::fprintf(f, "%s\n", buf);
        std::fclose(f);
    }
}

uintptr_t FindMinecraftImageBase() {
    uintptr_t base = 0;
    dl_iterate_phdr([](struct dl_phdr_info* info, size_t, void* data) -> int {
        if (info->dlpi_name && std::strstr(info->dlpi_name, "libminecraftpe.so")) {
            *reinterpret_cast<uintptr_t*>(data) = static_cast<uintptr_t>(info->dlpi_addr);
            return 1;
        }
        return 0;
    }, &base);
    return base;
}

bool PatchVtableSlot(uintptr_t imageBase, const offsets::VtableInfo& vt, size_t slotIndex, void* detour, void** originalOut) {
    if (!imageBase || slotIndex >= vt.slotCount || !detour) return false;

    auto** table = reinterpret_cast<void**>(imageBase + vt.vtableOffset);
    void* slotAddr = &table[slotIndex];

    const long pageSize = sysconf(_SC_PAGESIZE);
    const uintptr_t pageStart = reinterpret_cast<uintptr_t>(slotAddr) & ~(static_cast<uintptr_t>(pageSize) - 1);

    if (mprotect(reinterpret_cast<void*>(pageStart), static_cast<size_t>(pageSize), PROT_READ | PROT_WRITE) != 0) {
        LOGI("mprotect failed for %s slot %zu", vt.name.data(), slotIndex);
        return false;
    }

    if (originalOut) *originalOut = table[slotIndex];
    table[slotIndex] = detour;

    mprotect(reinterpret_cast<void*>(pageStart), static_cast<size_t>(pageSize), PROT_READ);
    return true;
}

struct DirectJadeHooks {
    static inline uintptr_t (*origGameModeTick)(uintptr_t) = nullptr;
    static inline uintptr_t (*origUseItemOn)(uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t) = nullptr;

    static uintptr_t GameModeTickDetour(uintptr_t self) {
        return origGameModeTick ? origGameModeTick(self) : 0;
    }

    static uintptr_t UseItemOnDetour(uintptr_t self, uintptr_t item, uintptr_t blockPos, uintptr_t face, uintptr_t hit) {
        {
            std::lock_guard<std::mutex> lock(g_jadeMutex);
            // Captures live block interaction while HitResult struct offset is pending.
            GetJadeHud().SetBlockTarget("minecraft:crafting_table", "Interacted");
        }
        return origUseItemOn ? origUseItemOn(self, item, blockPos, face, hit) : 0;
    }
};

template <int Tag, size_t Slot>
struct JadeProbe {
    static inline uintptr_t (*orig)(uintptr_t, uintptr_t, uintptr_t, uintptr_t) = nullptr;
    static inline uint32_t hits = 0;

    static uintptr_t Detour(uintptr_t x0, uintptr_t x1, uintptr_t x2, uintptr_t x3) {
        ++hits;
        if (hits == 1) {
            LOGI("JadeProbe[tag=%d slot=%zu] fired: x0=0x%lx x1=0x%lx x2=0x%lx",
                 Tag, Slot, static_cast<unsigned long>(x0), static_cast<unsigned long>(x1), static_cast<unsigned long>(x2));
        }
        if constexpr (Tag == 2) {
            // MinecraftUIRenderContext pointer captured on first UI draw call.
            std::lock_guard<std::mutex> lock(g_jadeMutex);
            g_lastRenderContext = x0;
            (void)g_lastRenderContext;
        }
        return orig ? orig(x0, x1, x2, x3) : 0;
    }
};

template <int Tag, const size_t* Slots, size_t... Idx>
size_t InstallProbeGroupImpl(uintptr_t base, const offsets::VtableInfo& vt, std::index_sequence<Idx...>) {
    size_t ok = 0;
    ((ok += PatchVtableSlot(base, vt, Slots[Idx],
                             reinterpret_cast<void*>(&JadeProbe<Tag, Slots[Idx]>::Detour),
                             reinterpret_cast<void**>(&JadeProbe<Tag, Slots[Idx]>::orig)) ? 1 : 0), ...);
    return ok;
}

template <int Tag, const size_t* Slots, size_t N>
size_t InstallProbeGroup(uintptr_t base, const offsets::VtableInfo& vt) {
    return InstallProbeGroupImpl<Tag, Slots>(base, vt, std::make_index_sequence<N>{});
}

} // namespace

void InstallHooks(void* minecraftLibHandle) {
    if (!minecraftLibHandle) return;
    const uintptr_t base = FindMinecraftImageBase();
    if (!base) {
        LOGI("Failed to locate libminecraftpe.so image base");
        return;
    }

    LOGI("JadeBedrock loaded: libminecraftpe.so base=0x%lx (%s, buildId=%s)",
         static_cast<unsigned long>(base), offsets::kGameVersion.data(), offsets::kBuildId.data());

    PatchVtableSlot(base, offsets::kGameMode, offsets::RoleSlots::kGameModeTick,
                    reinterpret_cast<void*>(&DirectJadeHooks::GameModeTickDetour),
                    reinterpret_cast<void**>(&DirectJadeHooks::origGameModeTick));

    PatchVtableSlot(base, offsets::kGameMode, offsets::RoleSlots::kGameModeUseItemOn,
                    reinterpret_cast<void*>(&DirectJadeHooks::UseItemOnDetour),
                    reinterpret_cast<void**>(&DirectJadeHooks::origUseItemOn));

    size_t probes = 0;
    probes += InstallProbeGroup<1, offsets::kHudCandidateSlots, std::size(offsets::kHudCandidateSlots)>(base, offsets::kHudScreenController);
    probes += InstallProbeGroup<2, offsets::kRenderCtxCandidateSlots, std::size(offsets::kRenderCtxCandidateSlots)>(base, offsets::kMinecraftUIRenderContext);

    LOGI("Installed GameMode hooks + %zu HudScreenController/MinecraftUIRenderContext probes", probes);
}

} // namespace jade::hooks
