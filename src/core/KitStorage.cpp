#include "KitStorage.hpp"
#include <Geode/loader/SettingV3.hpp>
#include <tuple>
#include <utility>

namespace sdi::kits {
    namespace {
        struct PaletteLinks {
            bool colors = geode::Mod::get()->getSettingValue<bool>("link-p2-colors");
            bool glow = geode::Mod::get()->getSettingValue<bool>("link-p2-glow");

            PaletteLinks() {
                geode::listenForSettingChanges<bool>("link-p2-colors", [this](bool value) {
                    colors = value;
                    AppearanceChanged{}.send();
                });
                geode::listenForSettingChanges<bool>("link-p2-glow", [this](bool value) {
                    glow = value;
                    AppearanceChanged{}.send();
                });
            }
        };

        PaletteLinks const& paletteLinks() {
            static PaletteLinks links;
            return links;
        }

        constexpr auto fields = std::tuple{
            cube, ship, ball, ufo, wave, robot, spider, swing, jetpack, trail, shipFire,
            deathEffect, primary, secondary, glowColor, glow, explode,
        };

        template <class T>
        bool decodeField(IconKit& kit, Field<T> const& field, matjson::Value const& value) {
            if constexpr (std::is_same_v<T, bool>) {
                auto parsed = value.asBool();
                if (!parsed.isOk()) return false;
                kit.*field.member = parsed.unwrap();
            } else {
                auto parsed = value.asInt();
                if (!parsed.isOk() || !std::in_range<int>(parsed.unwrap())) return false;
                auto minimum = field.member == &IconKit::glowColor ? -1 : 0;
                if (parsed.unwrap() < minimum) return false;
                kit.*field.member = static_cast<int>(parsed.unwrap());
            }
            return true;
        }
    }

    IconKit load(KitSlot slot) {
        IconKit kit;
        std::apply([&](auto const&... field) { ((kit.*field.member = read(slot, field)), ...); }, fields);
        return kit;
    }

    bool linksColors() { return paletteLinks().colors; }
    bool linksGlow() { return paletteLinks().glow; }

    int effectiveGlowColor(KitSlot slot) {
        auto source = slot == KitSlot::P2 && linksGlow() ? KitSlot::P1 : slot;
        auto color = read(source, glowColor);
        return color == -1 ? readEffective(source, secondary) : color;
    }

    IconKit loadEffective(KitSlot slot) {
        auto kit = load(slot);
        if (slot == KitSlot::P1) return kit;
        if (linksColors()) {
            kit.primary = read(KitSlot::P1, primary);
            kit.secondary = read(KitSlot::P1, secondary);
        }
        kit.glow = readEffective(slot, glow);
        kit.glowColor = effectiveGlowColor(slot);
        return kit;
    }

    void save(KitSlot slot, IconKit const& kit) {
        std::apply([&](auto const&... field) { (write(slot, field, kit.*field.member), ...); }, fields);
    }

    matjson::Value encode(IconKit const& kit) {
        auto value = matjson::makeObject({});
        std::apply([&](auto const&... field) { ((value[field.key] = kit.*field.member), ...); }, fields);
        return value;
    }

    std::optional<IconKit> decode(matjson::Value const& value) {
        if (!value.isObject()) return std::nullopt;
        IconKit kit;
        auto valid = std::apply([&](auto const&... field) {
            return (decodeField(kit, field, value[field.key]) && ...);
        }, fields);
        if (!valid) return std::nullopt;
        return kit;
    }

    int IconKit::*frame(IconType type) {
        switch (type) {
            case IconType::Cube: return &IconKit::cube;
            case IconType::Ship: return &IconKit::ship;
            case IconType::Ball: return &IconKit::ball;
            case IconType::Ufo: return &IconKit::ufo;
            case IconType::Wave: return &IconKit::wave;
            case IconType::Robot: return &IconKit::robot;
            case IconType::Spider: return &IconKit::spider;
            case IconType::Swing: return &IconKit::swing;
            case IconType::Jetpack: return &IconKit::jetpack;
            default: return nullptr;
        }
    }
}
