#pragma once
#include <array>

namespace sdi::kits {
    using LinkValues = std::array<bool, 6>;

    constexpr LinkValues fullKitLinks(bool enabled) {
        return {enabled, enabled, enabled, enabled, enabled, false};
    }

    inline LinkValues migrateLegacyLinks(LinkValues values, bool oldColors, bool paletteMigrated) {
        if (oldColors && !paletteMigrated) {
            values[1] = true;
            values[2] = true;
        }

        return values;
    }
}
