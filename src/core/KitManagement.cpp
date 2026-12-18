#include "KitManagement.hpp"

namespace sdi::kits {
    KitPair capture() {
        return {load(KitSlot::P1), load(KitSlot::P2)};
    }

    bool finishOperation(KitPair const &before) {
        if (before == capture()) {
            return false;
        }
        KitOperation{}.send(before, false);
        AppearanceChanged{}.send();

        return true;
    }

    bool swap() {
        auto before = capture();

        if (before.p1 == before.p2) {
            return false;
        }
        save(KitSlot::P1, before.p2);
        save(KitSlot::P2, before.p1);

        return finishOperation(before);
    }

    bool resetP2() {
        auto before = capture();

        if (before.p2 == IconKit{}) {
            return false;
        }
        save(KitSlot::P2, IconKit{});

        return finishOperation(before);
    }

    bool undo(KitHistory &history) {
        if (history.empty()) {
            return false;
        }
        auto before = capture();
        auto pair = history.back();
        history.pop_back();
        save(KitSlot::P1, pair.p1);
        save(KitSlot::P2, pair.p2);
        KitOperation{}.send(before, true);
        AppearanceChanged{}.send();

        return true;
    }
}
