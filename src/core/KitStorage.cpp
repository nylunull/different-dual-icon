#include "KitFields.hpp"
#include "../compatibility/MoreIcons.hpp"

namespace sdi::kits {
    using detail::fields;

    namespace {
        bool matches(Category category, Link link) {
            switch (category) {
                case Category::All:
                    return true;
                case Category::Icons:
                    return link == Link::Icons;
                case Category::Colors:
                    return link == Link::Primary || link == Link::Secondary || link == Link::Glow;
                case Category::Effects:
                    return link == Link::Effects;
            }

            return false;
        }

    }

    std::string customIcon(KitSlot slot, IconType type, bool effective) {
        auto index = std::ranges::find(customIconTypes, type);

        if (index == customIconTypes.end()) {
            return {};
        }

        if (slot == KitSlot::P1 || (effective && isLinked(frame(type) ? Link::Icons : Link::Effects))) {
            return compatibility::primaryCustomIcon(type);
        }

        return geode::Mod::get() -> getSavedValue<std::string>("custom-icon-p2-" + std::to_string(index - customIconTypes.begin()));
    }

    void setCustomIcon(KitSlot slot, IconType type, std::string const &name) {
        auto index = std::ranges::find(customIconTypes, type);

        if (index == customIconTypes.end() || customIcon(slot, type) == name) {
            return;
        }

        if (slot == KitSlot::P1) {
            compatibility::setPrimaryCustomIcon(type, name);
        } else {
            geode::Mod::get() -> setSavedValue("custom-icon-p2-" + std::to_string(index - customIconTypes.begin()), name);
        }
    }

    IconKit load(KitSlot slot) {
        IconKit kit;

        std::apply([&](auto const &...field) { ((kit.*field.member = read(slot, field)), ...); }, fields);

        kit.palettes = modePalettes(slot);

        for (size_t i = 0; i < customIconTypes.size(); ++i) {
            kit.customIcons[i] = customIcon(slot, customIconTypes[i]);
        }

        return kit;
    }

    bool hasSavedP2Kit() {
        auto mod = geode::Mod::get();

        return modePalettes(KitSlot::P2) != ModePalettes{} || std::apply([mod](auto const &...field) { return (mod -> hasSavedValue(field.key) || ...); }, fields);
    }

    int effectiveGlowColor(KitSlot slot) {
        return resolvePalette(slot).glowColor;
    }

    IconKit loadEffective(KitSlot slot) {
        IconKit kit;

        std::apply([&](auto const &...field) { ((kit.*field.member = readEffective(slot, field)), ...); }, fields);

        return kit;
    }

    void save(KitSlot slot, IconKit const &kit) {
        std::apply([&](auto const &...field) { (write(slot, field, kit.*field.member), ...); }, fields);

        saveModePalettes(slot, kit.palettes);

        for (size_t i = 0; i < customIconTypes.size(); ++i) {
            setCustomIcon(slot, customIconTypes[i], kit.customIcons[i]);
        }
    }

    void copy(KitSlot from, KitSlot to, Category category) {
        auto source = load(from);

        std::apply([&](auto const &...fieldsInKit) {
            auto copyField = [&](auto const &field) {

                if (matches(category, field.link)) {
                    write(to, field, source.*field.member);
                }
            };

            (copyField(fieldsInKit), ...);
        }, fields);

        for (size_t i = 0; i < customIconTypes.size(); ++i) {
            auto type = customIconTypes[i];

            if (matches(category, frame(type) ? Link::Icons : Link::Effects)) {
                setCustomIcon(to, type, source.customIcons[i]);
            }
        }

        if (category == Category::All || category == Category::Colors) {
            saveModePalettes(to, source.palettes);
        }
    }
}
