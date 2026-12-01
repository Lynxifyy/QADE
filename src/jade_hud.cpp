#include "jade_hud.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

namespace jade {

std::string PrettyBlockName(std::string_view blockId) {
    const size_t colon = blockId.find(':');
    std::string_view shortId = (colon == std::string_view::npos) ? blockId : blockId.substr(colon + 1);
    std::string out;
    out.reserve(shortId.size());
    bool cap = true;
    for (char ch : shortId) {
        if (ch == '_') {
            out.push_back(' ');
            cap = true;
        } else if (cap) {
            out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
            cap = false;
        } else {
            out.push_back(ch);
        }
    }
    return out;
}

std::string ResolveBlockTexturePath(std::string_view blockId, int honeyLevel) {
    if (blockId == "minecraft:bee_nest") {
        return honeyLevel >= 5 ? "textures/blocks/bee_nest_front_honey" : "textures/blocks/bee_nest_front";
    }
    if (blockId == "minecraft:beehive") {
        return honeyLevel >= 5 ? "textures/blocks/beehive_front_honey" : "textures/blocks/beehive_front";
    }
    if (blockId == "minecraft:grass_block") return "textures/blocks/grass_side_carried";
    if (blockId == "minecraft:short_grass") return "textures/blocks/tallgrass";
    if (blockId == "minecraft:birch_log") return "textures/blocks/log_birch";
    if (blockId == "minecraft:oak_log") return "textures/blocks/log_oak";
    if (blockId == "minecraft:spruce_log") return "textures/blocks/log_spruce";
    if (blockId == "minecraft:furnace") return "textures/blocks/furnace_front_off";
    if (blockId == "minecraft:lit_furnace") return "textures/blocks/furnace_front_on";
    if (blockId == "minecraft:chest") return "textures/blocks/chest_front";
    if (blockId == "minecraft:crafting_table") return "textures/blocks/crafting_table_top";
    if (blockId == "minecraft:oak_planks") return "textures/blocks/planks_oak";
    if (blockId == "minecraft:birch_planks") return "textures/blocks/planks_birch";

    const size_t colon = blockId.find(':');
    std::string_view shortId = (colon == std::string_view::npos) ? blockId : blockId.substr(colon + 1);
    return std::string("textures/blocks/") + std::string(shortId);
}

void JadeHudController::SetBlockTarget(std::string_view blockId, std::string_view detail, int honeyLevel) {
    target_.valid = true;
    target_.isMob = false;
    target_.displayName = PrettyBlockName(blockId);
    target_.detailLine = std::string(detail);
    target_.texturePath = ResolveBlockTexturePath(blockId, honeyLevel);
}

void JadeHudController::SetMobTarget(std::string_view mobName, float hpCurrent, float hpMax) {
    target_.valid = true;
    target_.isMob = true;
    target_.displayName = std::string(mobName);
    target_.hpCurrent = hpCurrent;
    target_.hpMax = hpMax;
    target_.texturePath = "textures/ui/heart";
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.0f / %.0f HP", std::ceil(hpCurrent), std::ceil(hpMax));
    target_.detailLine = buf;
}

void JadeHudController::ClearTarget() {
    target_.valid = false;
}

const JadeTargetInfo& JadeHudController::CurrentTarget() const { return target_; }
const JadeLayout& JadeHudController::Layout() const { return layout_; }

std::string JadeHudController::FormatTooltipText() const {
    if (!target_.valid) return {};
    std::string out = "§f§l" + target_.displayName;
    if (!target_.detailLine.empty()) {
        out += "\n" + target_.detailLine;
    }
    out += "\n§9§o" + target_.namespaceLabel;
    return out;
}

JadeHudController& GetJadeHud() {
    static JadeHudController instance;
    return instance;
}

} // namespace jade
