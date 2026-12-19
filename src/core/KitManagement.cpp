#include "KitManagement.hpp"

namespace sdi::kits {
    KitPair capture() {
        auto mod = geode::Mod::get();

        return {
            load(KitSlot::P1), load(KitSlot::P2), kitLinks(),
            mod -> getSavedValue<int64_t>("lastmode", 0), mod -> getSavedValue<int64_t>("lasttype", 0)
        };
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

    IconType garagePreviewMode(KitSlot slot) {
        auto mode = slot == KitSlot::P1 || isLinked(Link::Icons) ? GameManager::get() -> m_playerIconType : static_cast<IconType>(geode::Mod::get() -> getSavedValue<int64_t>("lastmode", 0));

        return frame(mode) ? mode : IconType::Cube;
    }

    void setP2PreviewMode(IconType mode) {
        if (!frame(mode)) {
            return;
        }

        auto mod = geode::Mod::get();
        auto value = static_cast<int64_t>(mode);

        mod -> setSavedValue("lastmode", value);
        mod -> setSavedValue("lasttype", value);
    }

    bool setFullLink(bool enabled) {
        auto before = capture();

        saveKitLinks(fullKitLinks(enabled));

        return finishOperation(before);
    }

    bool resetP2() {
        auto before = capture();

        save(KitSlot::P2, IconKit{});

        saveKitLinks({});

        setP2PreviewMode(IconType::Cube);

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
        saveKitLinks(pair.links);

        geode::Mod::get() -> setSavedValue("lastmode", pair.p2Mode);
        geode::Mod::get() -> setSavedValue("lasttype", pair.p2Type);

        KitOperation{}.send(before, true);
        AppearanceChanged{}.send();

        return true;
    }
}
