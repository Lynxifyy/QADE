#pragma once
#include <cstdint>
#include <string>
#include <string_view>

namespace jade {

struct ColorRGBA {
    float r, g, b, a;
};

struct JadeLayout {
    float paddingX = 8.0f;
    float paddingY = 5.0f;
    float iconSize = 24.0f;
    float gap = 6.0f;
    ColorRGBA bg{16.0f / 255.0f, 16.0f / 255.0f, 22.0f / 255.0f, 0.83f};
    ColorRGBA border{62.0f / 255.0f, 64.0f / 255.0f, 82.0f / 255.0f, 0.94f};
};

struct JadeTargetInfo {
    bool valid = false;
    bool isMob = false;
    std::string displayName;
    std::string detailLine;
    std::string namespaceLabel = "Minecraft";
    std::string texturePath;
    float hpCurrent = 0.0f;
    float hpMax = 0.0f;
};

std::string ResolveBlockTexturePath(std::string_view blockId, int honeyLevel = 0);
std::string PrettyBlockName(std::string_view blockId);

class JadeHudController {
public:
    void SetBlockTarget(std::string_view blockId, std::string_view detail = "", int honeyLevel = 0);
    void SetMobTarget(std::string_view mobName, float hpCurrent, float hpMax);
    void ClearTarget();

    const JadeTargetInfo& CurrentTarget() const;
    const JadeLayout& Layout() const;
    std::string FormatTooltipText() const;

private:
    JadeTargetInfo target_{};
    JadeLayout layout_{};
};

JadeHudController& GetJadeHud();

} // namespace jade
