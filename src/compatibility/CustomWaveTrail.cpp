#include "CompatibilityManager.hpp"
#include <Geode/loader/SettingV3.hpp>
#include <array>

namespace {
    struct CustomWaveTrailOverrides {
        std::array<bool, 2> active{};

        CustomWaveTrailOverrides() {
            auto mod = geode::Loader::get() -> getLoadedMod("lc3i.custom_wave_trail");

            if (!mod) {
                return;
            }

            refresh(mod);
            geode::listenForAllSettingChanges([this, mod](std::string_view key, std::shared_ptr<geode::SettingV3>) {
                if (key == "wave-color" || key == "wave-rgb" || key == "separate-wave-color" || key == "separate-wave-rgb") {
                    refresh(mod);
                }
            }, mod);
        }

        void refresh(geode::Mod *mod) {
            active = {};
            for (auto [key, separateKey] : {
                     std::pair{"wave-color", "separate-wave-color"},
                     std::pair{"wave-rgb", "separate-wave-rgb"},
                 }) {
                auto setting = mod -> getSetting(key);
                matjson::Value value;

                if (!setting || !setting -> save(value)) {
                    continue;
                }

                auto const &config = value;
                bool separate = mod -> getSettingValue<bool>(separateKey);
                active[0] |= config["p1"]["enabled"].asBool().unwrapOr(false);
                active[1] |= config[separate ? "p2" : "p1"]["enabled"].asBool().unwrapOr(false);
            }
        }
    };
}

bool sdi::compatibility::overridesWaveColor(bool isPlayer2) {
    static CustomWaveTrailOverrides overrides;

    return overrides.active[isPlayer2];
}
