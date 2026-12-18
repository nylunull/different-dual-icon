#pragma once
#include "../../core/IconKit.hpp"
#include <Geode/Geode.hpp>

namespace sdi::ui {
    struct GaragePreviewPalette {
        KitSlot slot;
        IconType mode;
        std::optional<Palette> lastApplied;
    };

    inline constexpr auto garagePaletteKey = "nylunull.different_dual_icon/garage-preview-palette";

    inline void registerGaragePreview(SimplePlayer *preview, KitSlot slot, IconType mode) {
        preview -> setUserObject(garagePaletteKey, geode::cocos::makeObjWrapper(GaragePreviewPalette {slot, mode, {}}));
    }

    inline GaragePreviewPalette *garagePreviewPalette(SimplePlayer *preview) {
        auto state = static_cast<geode::ObjWrapper<GaragePreviewPalette> *>(preview -> getUserObject(garagePaletteKey));

        return state ? &state -> getValue() : nullptr;
    }
}
