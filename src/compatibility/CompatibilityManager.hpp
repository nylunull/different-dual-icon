#pragma once

#include <Geode/Geode.hpp>

namespace sdi::compatibility {
    inline geode::Mod *loadedIconSave() {
        return geode::Loader::get() -> getLoadedMod("thesillydoggo.icon_kit_switcher");
    }

    inline bool supportsDualPresets(geode::Mod *mod) {
        // This version provides the button targets and saved-icons-v2 format used by SDI.
        return mod && mod -> getVersion() == geode::VersionInfo(1, 1, 3);
    }

    bool overridesWaveColor(bool isPlayer2);

    std::optional<cocos2d::ccColor3B> customWaveColor(bool kitP2, double time);

    void applySwappedWaveBlend(HardStreak *trail, bool kitP2, cocos2d::ccColor3B color);
}
