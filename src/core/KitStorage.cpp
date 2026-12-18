#include "KitFields.hpp"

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

    IconKit load(KitSlot slot) {
        IconKit kit;
        std::apply([&](auto const &...field) { ((kit.*field.member = read(slot, field)), ...); }, fields);
        kit.palettes = modePalettes(slot);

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

        if (category == Category::All || category == Category::Colors) {
            saveModePalettes(to, source.palettes);
        }
    }
}
