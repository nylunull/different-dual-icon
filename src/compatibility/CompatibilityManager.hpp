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
}
