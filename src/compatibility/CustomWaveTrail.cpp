#include "CompatibilityManager.hpp"
#include <Geode/loader/SettingV3.hpp>
#include <array>
#include <cmath>

namespace {
    using namespace geode::prelude;

    struct WaveStyle {
        std::optional<ccColor3B> fixed;
        double rgbSpeed = 0.;
        double saturation = 1.;
        bool solid = false;

        bool overridesColor() const {
            return fixed.has_value() || rgbSpeed > 0.;
        }
    };

    struct CustomWaveTrailSettings {
        std::array<WaveStyle, 2> styles{};

        CustomWaveTrailSettings() {
            auto mod = Loader::get() -> getLoadedMod("lc3i.custom_wave_trail");

            if (!mod) {
                return;
            }

            refresh(mod);
            listenForAllSettingChanges([this, mod](std::string_view key, std::shared_ptr<SettingV3>) {
                if (key == "wave-color" || key == "wave-rgb" || key == "solid-wave-trail" || key == "separate-wave-color" || key == "separate-wave-rgb" || key == "separate-solid-wave-trail") {
                    refresh(mod);
                }
            }, mod);
        }

        void refresh(Mod *mod) {
            auto read = [mod](char const *key) {
                matjson::Value value;

                if (auto setting = mod -> getSetting(key)) {
                    setting -> save(value);
                }

                return value;
            };

            auto const fixed = read("wave-color");
            auto const rgb = read("wave-rgb");
            auto const solid = read("solid-wave-trail");

            bool separateFixed = mod -> getSettingValue<bool>("separate-wave-color");
            bool separateRGB = mod -> getSettingValue<bool>("separate-wave-rgb");
            bool separateSolid = mod -> getSettingValue<bool>("separate-solid-wave-trail");

            for (size_t slot = 0; slot < styles.size(); ++slot) {
                WaveStyle style;

                auto const &colorConfig = fixed[slot && separateFixed ? "p2" : "p1"];
                auto const &rgbConfig = rgb[slot && separateRGB ? "p2" : "p1"];

                style.solid = solid[slot && separateSolid ? "p2" : "p1"].asBool().unwrapOr(false);

                if (colorConfig["enabled"].asBool().unwrapOr(false)) {
                    auto const &color = colorConfig["color"];
                    auto channel = [&color](char const *key) {
                        return static_cast<GLubyte>(std::clamp(color[key].asInt().unwrapOr(255), int64_t{0}, int64_t{255}));
                    };

                    style.fixed = ccc3(channel("r"), channel("g"), channel("b"));
                }

                if (rgbConfig["enabled"].asBool().unwrapOr(false)) {
                    double speed = rgbConfig["speed"].asDouble().unwrapOr(1.);
                    double saturation = rgbConfig["saturation"].asDouble().unwrapOr(1.);

                    style.rgbSpeed = std::isfinite(speed) && speed > 0. ? speed : 1.;
                    style.saturation = std::isfinite(saturation) ? std::clamp(saturation, 0., 1.) : 1.;
                }

                styles[slot] = style;
            }
        }
    };

    CustomWaveTrailSettings const &settings() {
        static CustomWaveTrailSettings config;
        return config;
    }
}

bool sdi::compatibility::overridesWaveColor(bool isPlayer2) {
    return settings().styles[isPlayer2].overridesColor();
}

std::optional<cocos2d::ccColor3B> sdi::compatibility::customWaveColor(bool kitP2, double time) {
    auto const &style = settings().styles[kitP2];

    if (style.rgbSpeed <= 0.) {
        return style.fixed;
    }

    double phase = std::fmod(std::max(0., time) * style.rgbSpeed / 5., 1.);

    auto channel = [&style, phase](double offset) {
        double sector = std::fmod(phase * 6. + offset, 6.);
        double component = std::clamp(std::min(sector, 4. - sector), 0., 1.);
        return static_cast<GLubyte>((1. - style.saturation * component) * 255.);
    };

    return ccc3(channel(5.), channel(3.), channel(1.));
}

void sdi::compatibility::applySwappedWaveBlend(HardStreak *trail, bool kitP2, cocos2d::ccColor3B color) {
    auto const &styles = settings().styles;

    if (!styles[0].overridesColor() && !styles[1].overridesColor() && !styles[0].solid && !styles[1].solid) {
        return;
    }

    bool solid = styles[kitP2].solid || color == ccc3(0, 0, 0);
    trail -> m_isSolid = solid;
    trail -> setBlendFunc({GL_SRC_ALPHA, static_cast<GLenum>(solid ? GL_ONE_MINUS_SRC_ALPHA : GL_ONE)});
}
