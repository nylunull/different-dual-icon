#include "../src/core/ModePalette.hpp"
#include "../src/core/DualState.hpp"
#include <cassert>

int main() {
    using namespace sdi;

    Palette general{10, 20, -1, true};
    assert(withOverrides(general, {}) == general);

    auto partial = withOverrides(general, {0, std::nullopt, std::nullopt, false});
    assert((partial == Palette{0, 20, -1, false}));

    ModePalettes p1{}, p2{};

    for (size_t mode = 0; mode < modeKeys.size(); ++mode) {
        auto offset = static_cast<int>(mode);
        p1[mode] = {10 + offset, 20 + offset, -1, true};
        p2[mode] = {30 + offset, 40 + offset, -1, false};
    }

    for (size_t mode = 0; mode < modeKeys.size(); ++mode) {
        auto first = withOverrides(general, p1[mode]);
        auto second = withOverrides(general, p2[mode]);

        for (unsigned mask = 0; mask < 16; ++mask) {
            bool primary = mask & 1, secondary = mask & 2, glow = mask & 4, invert = mask & 8;
            auto effective = resolveLinkedPalette(second, first, primary, secondary, glow, invert);

            assert(effective.primary == (primary ? (invert ? first.secondary : first.primary) : second.primary));
            assert(effective.secondary == (secondary ? (invert ? first.primary : first.secondary) : second.secondary));
            assert(effective.glow == glow);
            assert(effective.glowColor == (glow ? first.secondary : effective.secondary));
            assert(p2[mode].primary == second.primary);
        }
    }

    Palette own {30, 40, 0, false};
    Palette linkedSource {10, 20, 77, true};

    assert((resolveLinkedPalette(own, linkedSource, true, true, false, true) == Palette {20, 10, 0, false}));
    assert((resolveLinkedPalette(own, linkedSource, false, false, true, true) == Palette {30, 40, 77, true}));

    own.glowColor = -1;

    assert((resolveLinkedPalette(own, linkedSource, false, true, false, true) == Palette {30, 10, 10, false}));

    DualState dual;

    assert(dual.kitFor(false) == KitSlot::P1);
    dual.exit(true, true);

    assert(dual.kitFor(false) == KitSlot::P2);
    assert(dual.kitFor(true) == KitSlot::P1);
    dual.reset();

    assert(dual.kitFor(false) == KitSlot::P1);
}
