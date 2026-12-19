#pragma once
#include "KitStorage.hpp"
#include <vector>

namespace sdi::kits {
    struct KitPair {
        IconKit p1;
        IconKit p2;
        LinkValues links;
        int64_t p2Mode;
        int64_t p2Type;

        bool operator == (KitPair const &) const = default;
    };

    using KitHistory = std::vector<KitPair>;
    struct KitOperation : geode::Event<KitOperation, bool(KitPair const &, bool undoing)> {};

    KitPair capture();

    bool finishOperation(KitPair const &before);
    bool swap();

    IconType garagePreviewMode(KitSlot slot);

    void setP2PreviewMode(IconType mode);

    bool setFullLink(bool enabled);
    bool resetP2();
    bool undo(KitHistory &history);
}
