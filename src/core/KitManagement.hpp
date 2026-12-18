#pragma once
#include "KitStorage.hpp"
#include <vector>

namespace sdi::kits {
    struct KitPair {
        IconKit p1;
        IconKit p2;

        bool operator==(KitPair const &) const = default;
    };

    using KitHistory = std::vector<KitPair>;
    struct KitOperation : geode::Event<KitOperation, bool(KitPair const &, bool undoing)> {};

    KitPair capture();
    bool finishOperation(KitPair const &before);
    bool swap();
    bool resetP2();
    bool undo(KitHistory &history);
}
