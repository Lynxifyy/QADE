#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace jade::offsets {

inline constexpr std::string_view kGameVersion = "1.26.60.4";
inline constexpr std::string_view kBuildId = "eb291b883dfdfaff70c4999c2eabd61885ae3e15";
inline constexpr std::string_view kLibrarySha256Standard = "59695618737df19dee3334157803dff5049865076e68125b0c20e5893836d12f";
inline constexpr std::string_view kLibrarySha256Xbox = "86311ef13fac65cfaa71d04d9d0cccaf45ac9a838879d3e5c362515727666d6e";

struct VtableInfo {
    std::string_view name;
    uintptr_t vtableOffset;
    uintptr_t typeInfoOffset;
    size_t slotCount;
};

// Verified 1.26.60.4 vtables
inline constexpr VtableInfo kHudScreenController = {"HudScreenController", 0x139bbdc0ULL, 0x139bc338ULL, 54ULL};
inline constexpr VtableInfo kMinecraftUIRenderContext = {"MinecraftUIRenderContext", 0x13a52f38ULL, 0x13a535e0ULL, 42ULL};
inline constexpr VtableInfo kGameMode = {"GameMode", 0x13d227c0ULL, 0x13d22b68ULL, 21ULL};
inline constexpr VtableInfo kPlayer = {"Player", 0x13d42cc8ULL, 0x13d449f0ULL, 249ULL};
inline constexpr VtableInfo kLocalPlayer = {"Player", 0x139f6e90ULL, 0x139f7ec0ULL, 247ULL};
inline constexpr VtableInfo kBlockSource = {"BlockSource", 0x13d6dcc0ULL, 0x13d6eaf0ULL, 67ULL};
inline constexpr VtableInfo kItemRenderer = {"ItemRenderer", 0x139d57c8ULL, 0x139d5aa0ULL, 15ULL};

// MicroX-verified struct field offsets observed in BEDROCK_OFFSETS_1.26.60.4.zip (microxVerified=50000):
struct MicroXFields {
    // MinecraftUIRenderContext: slots 5 & 6 both write [this + 136] (render batch buffer)
    static constexpr uint32_t kUiCtxBatchBuffer = 136;
    // MinecraftUIRenderContext: slots 13..17 all read [this + 16] (ScreenContext / ClientInstance)
    static constexpr uint32_t kUiCtxScreenContext = 16;
    // ScreenController / HudScreenController / ContainerScreenController common state fields:
    static constexpr uint32_t kScreenCtrlFieldA = 2264;
    static constexpr uint32_t kScreenCtrlFieldB = 2528;
};

struct RoleSlots {
    static constexpr int kGameModeTick = 9;
    static constexpr int kGameModeUseItemOn = 14;
    static constexpr int kItemRendererRender = 3;

    // MicroX + ABI verified MinecraftUIRenderContext draw slots (both write [this + 136]):
    static constexpr int kUiDrawTextCandidate = 5;  // int=7, writes [136]
    static constexpr int kUiDrawImageCandidate = 6; // int=6, flt=1, writes [136]
    static constexpr int kUiFlushCandidate = 8;     // int=2, flt=1, size=3720
};

inline constexpr size_t kHudCandidateSlots[] = {3, 7, 10, 18, 27, 31, 36, 40};
inline constexpr size_t kRenderCtxCandidateSlots[] = {5, 6, 8, 9, 10, 11, 12};

} // namespace jade::offsets
