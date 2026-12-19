#pragma once
#include "../../core/KitManagement.hpp"
#include <Geode/ui/Style.hpp>
#include <array>

namespace sdi::ui::tools {

    inline constexpr std::array categoryNames{ "Full Kit", "Icons Only", "Colors & Glow", "Effects Only" };

    inline constexpr std::array copyContents{
        "Icons, general and mode colors, glow and effects",
        "All nine icon modes",
        "General and per-mode colors and glow",
        "Trail, ship fire and death effects",
    };

    inline char const *playerName(KitSlot slot) {
        return slot == KitSlot::P1 ? "P1" : "P2";
    }

    inline char const *categoryName(kits::Category category) {
        return categoryNames[static_cast<size_t>(category)];
    }

    void requestCopy(KitSlot from, kits::Category category);
    void requestReset();
}
