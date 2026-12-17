#include "KitStorage.hpp"
#include "LinkMigration.hpp"
#include <array>
#include <tuple>
#include <utility>

namespace sdi::kits {
    namespace {
        constexpr std::array linkKeys{
            "link-p2-icons", "link-p2-primary", "link-p2-secondary",
            "link-p2-glow", "link-p2-effects", "invert-p2-colors",
        };

        constexpr std::array savedLinkKeys{
            "kit-link-icons", "kit-link-primary", "kit-link-secondary",
            "kit-link-glow", "kit-link-effects", "kit-link-invert",
        };
        constexpr auto linksMigratedKey = "migrated-kit-links-v1";

        struct Links {
            LinkValues values{};

            Links() {
                auto mod = geode::Mod::get();
                if (!mod->getSavedValue<bool>(linksMigratedKey, false)) {
                    auto& settings = mod->getSavedSettingsData();
                    LinkValues legacy{};
                    for (size_t i = 0; i < linkKeys.size(); ++i) {
                        legacy[i] = settings[linkKeys[i]].asBool().unwrapOr(false);
                    }
                    legacy = migrateLegacyLinks(legacy,
                        settings["link-p2-colors"].asBool().unwrapOr(false),
                        settings["migrated-p2-palette-links"].asBool().unwrapOr(false));
                    for (size_t i = 0; i < savedLinkKeys.size(); ++i) {
                        // Preserve values already written if a previous migration was interrupted.
                        if (!mod->hasSavedValue(savedLinkKeys[i])) {
                            mod->setSavedValue<bool>(savedLinkKeys[i], legacy[i]);
                        }
                    }
                    mod->setSavedValue<bool>(linksMigratedKey, true);
                }
                for (size_t i = 0; i < savedLinkKeys.size(); ++i) {
                    values[i] = mod->getSavedValue<bool>(savedLinkKeys[i], false);
                }
            }
        };

        Links& links() {
            static Links links;
            return links;
        }

        constexpr auto fields = std::tuple{
            cube, ship, ball, ufo, wave, robot, spider, swing, jetpack, trail, shipFire,
            deathEffect, primary, secondary, glowColor, glow, explode,
        };

        bool matches(Category category, Link link) {
            switch (category) {
                case Category::All: return true;
                case Category::Icons: return link == Link::Icons;
                case Category::Colors: return link == Link::Primary || link == Link::Secondary || link == Link::Glow;
                case Category::Effects: return link == Link::Effects;
            }
            return false;
        }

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

    bool isLinked(Link link) { return links().values[static_cast<size_t>(link)]; }

    void setLink(Link link, bool enabled) {
        if (isLinked(link) != enabled) {
            auto index = static_cast<size_t>(link);
            auto& state = links();
            state.values[index] = enabled;
            geode::Mod::get()->setSavedValue<bool>(savedLinkKeys[index], enabled);
            AppearanceChanged{}.send();
        }
    }

    bool hasSavedP2Kit() {
        auto mod = geode::Mod::get();
        return std::apply([mod](auto const&... field) { return (mod->hasSavedValue(field.key) || ...); }, fields);
    }

    int effectiveGlowColor(KitSlot slot) {
        auto source = slot == KitSlot::P2 && isLinked(Link::Glow) ? KitSlot::P1 : slot;
        auto color = read(source, glowColor);
        return color == -1 ? readEffective(source, secondary) : color;
    }

    IconKit loadEffective(KitSlot slot) {
        IconKit kit;
        std::apply([&](auto const&... field) { ((kit.*field.member = readEffective(slot, field)), ...); }, fields);
        return kit;
    }

    void save(KitSlot slot, IconKit const& kit) {
        std::apply([&](auto const&... field) { (write(slot, field, kit.*field.member), ...); }, fields);
    }

    void copy(KitSlot from, KitSlot to, Category category) {
        auto source = load(from);
        std::apply([&](auto const&... fieldsInKit) {
            auto copyField = [&](auto const& field) {
                if (matches(category, field.link)) write(to, field, source.*field.member);
            };
            (copyField(fieldsInKit), ...);
        }, fields);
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

    $on_mod(Loaded) {
        (void)links();
    }
}
