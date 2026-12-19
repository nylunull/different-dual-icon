#include "KitStorage.hpp"

namespace sdi::kits {
    void initializeKitLinks();

    namespace {
        bool useModeColors = false;

        constexpr std::array paletteKeys{"mode-palettes-p1-v1", "mode-palettes-p2-v1"};

        std::array<ModePalettes, 2> &storedPalettes() {
            static auto palettes = [] {
                std::array<ModePalettes, 2> values{};

                for (size_t i = 0; i < values.size(); ++i) {
                    values[i] = decodeModePalettes(geode::Mod::get() -> getSavedValue<matjson::Value>(paletteKeys[i]));
                }
                return values;
            }();

            return palettes;
        }
    }

    bool modeColorsEnabled() {
        return useModeColors;
    }

    std::optional<size_t> modeIndex(IconType mode) {
        if (!frame(mode)) {
            return std::nullopt;
        }

        return static_cast<size_t>(mode);
    }

    ModePalettes const &modePalettes(KitSlot slot) {
        return storedPalettes()[static_cast<size_t>(slot)];
    }

    void saveModePalettes(KitSlot slot, ModePalettes const &palettes) {
        auto index = static_cast<size_t>(slot);
        auto &stored = storedPalettes()[index];

        if (stored == palettes) {
            return;
        }

        stored = palettes;
        geode::Mod::get() -> setSavedValue(paletteKeys[index], encodeModePalettes(stored));
    }

    matjson::Value encodeModePalettes(ModePalettes const &palettes) {
        auto value = matjson::makeObject({});
        for (size_t i = 0; i < palettes.size(); ++i) {
            auto const &palette = palettes[i];

            if (palette == ModePalette{}) {
                continue;
            }
            auto entry = matjson::makeObject({});

            if (palette.primary) {
                entry["primary"] = *palette.primary;
            }

            if (palette.secondary) {
                entry["secondary"] = *palette.secondary;
            }

            if (palette.glowColor) {
                entry["glowColor"] = *palette.glowColor;
            }

            if (palette.glow) {
                entry["glow"] = *palette.glow;
            }

            value[modeKeys[i]] = std::move(entry);
        }

        return value;
    }

    ModePalettes decodeModePalettes(matjson::Value const &value) {
        ModePalettes palettes{};

        if (!value.isObject()) {
            return palettes;
        }

        auto readColor = [](matjson::Value const &field, int minimum) -> std::optional<int> {
            auto parsed = field.asInt();

            // GD 2.2091 uses byte-sized color indices. -1 is automatic glow.
            if (parsed.isErr() || parsed.unwrap() < minimum || parsed.unwrap() > 255) {
                return std::nullopt;
            }

            return static_cast<int>(parsed.unwrap());
        };

        for (size_t i = 0; i < palettes.size(); ++i) {
            auto const &entry = value[modeKeys[i]];

            if (!entry.isObject()) {
                continue;
            }

            auto glowEnabled = entry["glow"].asBool();
            palettes[i] = {
                readColor(entry["primary"], 0),
                readColor(entry["secondary"], 0),
                readColor(entry["glowColor"], -1),

                glowEnabled.isOk() ? std::optional{glowEnabled.unwrap()} : std::nullopt,
            };
        }

        return palettes;
    }

    Palette resolvePalette(KitSlot slot, std::optional<IconType> mode) {
        auto index = mode && modeColorsEnabled() ? modeIndex(*mode) : std::nullopt;
        auto local = [index](KitSlot player) {
            Palette base{read(player, primary), read(player, secondary), read(player, glowColor), read(player, glow)};

            return index ? withOverrides(base, modePalettes(player)[*index]) : base;
        };

        auto own = local(slot);

        if (slot == KitSlot::P1) {
            return resolveLinkedPalette(own, own, false, false, false, false);
        }

        bool linkPrimary = isLinked(Link::Primary);
        bool linkSecondary = isLinked(Link::Secondary);
        bool linkGlow = isLinked(Link::Glow);
        auto p1 = linkPrimary || linkSecondary || linkGlow ? local(KitSlot::P1) : own;

        return resolveLinkedPalette(own, p1, linkPrimary, linkSecondary, linkGlow, isLinked(Link::Invert));
    }

    $on_mod(Loaded) {
        initializeKitLinks();

        useModeColors = geode::Mod::get() -> getSettingValue<bool>("gamemode-colors");

        geode::listenForSettingChanges<bool>("gamemode-colors", [](bool enabled) {
            useModeColors = enabled;
            AppearanceChanged{}.send();
        });
    }
}
