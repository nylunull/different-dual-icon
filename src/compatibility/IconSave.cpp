#include "IconSave.hpp"
#include "ExternalIconActions.hpp"
#include "../core/KitManagement.hpp"
#include "CompatibilityManager.hpp"
#include "../core/KitStorage.hpp"
#include "../ui/Notifications.hpp"
#include <Geode/Geode.hpp>
#include <Geode/modify/CCMenuItemSpriteExtra.hpp>
#include <optional>
#include <utility>

using namespace geode::prelude;

namespace {
    using Rows = std::vector<matjson::Value>;
    constexpr auto pairKey = "icon-save-pairs-v1";
    struct PendingDelete {
        Rows expected;
        Rows pairs;
    };

    std::optional<PendingDelete> pendingDelete;

    Rows presets(Mod *mod) {
        return mod -> getSavedValue<Rows>("saved-icons-v2");
    }

    matjson::Value fingerprint(matjson::Value preset) {
        preset.erase("kitName");

        return preset;
    }

    void savePairs(Rows const &list, Rows const &pairs) {
        Rows records;
        for (size_t i = 0; i < list.size(); ++i) {
            auto entry = matjson::makeObject({});

            entry["preset"] = list[i];
            entry["pair"] = pairs[i];

            records.push_back(std::move(entry));
        }

        Mod::get() -> setSavedValue<Rows>(pairKey, records);
    }

    Rows matchPairs(Rows const &list) {
        auto records = Mod::get() -> getSavedValue<Rows>(pairKey, {});

        Rows pairs(list.size(), nullptr);

        // Match unique presets after external edits. Never apply an ambiguous P2 kit.
        for (size_t i = 0; i < list.size(); ++i) {
            for (bool exact : {true, false}) {
                auto key = exact ? list[i] : fingerprint(list[i]);
                auto same = [&](matjson::Value const &row) { return (exact ? row : fingerprint(row)) == key; };

                if (std::ranges::count_if(list, same) != 1) {
                    continue;
                }

                auto matches = [&](matjson::Value const &record) { return same(record["preset"]); };

                if (std::ranges::count_if(records, matches) == 1) {
                    pairs[i] = (*std::ranges::find_if(records, matches))["pair"];
                    break;
                }
            }
        }
        return pairs;
    }

    matjson::Value capturePair() {
        auto pair = matjson::makeObject({});
        auto primary = sdi::kits::load(sdi::KitSlot::P1);

        pair["p1CustomIcons"] = std::vector<std::string>(primary.customIcons.begin(), primary.customIcons.end());
        pair["p1ModePalettes"] = sdi::kits::encodeModePalettes(sdi::kits::modePalettes(sdi::KitSlot::P1));
        pair["p2ModePalettes"] = sdi::kits::encodeModePalettes(sdi::kits::modePalettes(sdi::KitSlot::P2));
        pair["p2"] = sdi::kits::encode(sdi::kits::load(sdi::KitSlot::P2));
        pair["p1ShipFire"] = sdi::kits::read(sdi::KitSlot::P1, sdi::kits::shipFire);
        pair["p1Explode"] = sdi::kits::read(sdi::KitSlot::P1, sdi::kits::explode);

        return pair;
    }

    bool applyPair(matjson::Value const &pair) {
        auto kit = sdi::kits::decode(pair["p2"]);
        auto fire = pair["p1ShipFire"].asInt();
        auto explode = pair["p1Explode"].asBool();

        if (!kit || !fire.isOk() || !std::in_range<int>(fire.unwrap()) || !explode.isOk()) {
            return false;
        }

        auto const &p1Modes = pair["p1ModePalettes"];
        auto const &p2Modes = pair["p2ModePalettes"];

        if ((!p1Modes.isNull() && !p1Modes.isObject()) || (!p2Modes.isNull() && !p2Modes.isObject())) {
            return false;
        }

        if (pair.contains("p1CustomIcons")) {
            auto names = pair["p1CustomIcons"].as<std::vector<std::string>>();

            if (!names.isOk() || names.unwrap().size() != sdi::kits::customIconTypes.size()) {
                return false;
            }

            for (size_t i = 0; i < sdi::kits::customIconTypes.size(); ++i) {
                sdi::kits::setCustomIcon(sdi::KitSlot::P1, sdi::kits::customIconTypes[i], names.unwrap()[i]);
            }
        } else if (!pair["p2"].contains("customIcons")) {
            kit -> customIcons = sdi::kits::load(sdi::KitSlot::P2).customIcons;
        }

        kit -> palettes = p2Modes.isObject() ? sdi::kits::decodeModePalettes(p2Modes) : sdi::kits::modePalettes(sdi::KitSlot::P2);

        sdi::kits::save(sdi::KitSlot::P2, *kit);

        if (p1Modes.isObject()) {
            sdi::kits::saveModePalettes(sdi::KitSlot::P1, sdi::kits::decodeModePalettes(p1Modes));
        }

        sdi::kits::write(sdi::KitSlot::P1, sdi::kits::shipFire, static_cast<int>(fire.unwrap()));
        sdi::kits::write(sdi::KitSlot::P1, sdi::kits::explode, explode.unwrap());

        return true;
    }

    void finishDeletion(Mod *mod) {
        if (!pendingDelete) {
            return;
        }

        auto list = presets(mod);

        if (list == pendingDelete -> expected) {
            savePairs(list, pendingDelete -> pairs);
            pendingDelete.reset();
        }
    }

    bool targetIs(CCObject *target, std::string_view name) {
        return target && geode::cocos::getObjectName(target) == name;
    }

    // The native Icon Save callback always sees P1. Restore the garage selection afterwards.
    struct SelectPrimary {
        bool previous = Mod::get() -> getSavedValue<bool>("2pselected", false);

        SelectPrimary() {
            Mod::get() -> setSavedValue<bool>("2pselected", false);
        }

        ~SelectPrimary() {
            Mod::get() -> setSavedValue<bool>("2pselected", previous);
        }
    };
}

class $modify(SDIIconSaveButton, CCMenuItemSpriteExtra) {
    void activate() {
        if (sdi::compatibility::applyExternalIconAction(this, m_pListener, [](auto button) {
            button -> CCMenuItemSpriteExtra::activate();
        })) {
            return;
        }

        auto mod = sdi::compatibility::loadedIconSave();

        if (!sdi::compatibility::supportsDualPresets(mod) || !m_pListener) {
            return CCMenuItemSpriteExtra::activate();
        }

        finishDeletion(mod);

        bool add = isSpriteFrameName(this, "GJ_newBtn_001.png");
        bool use = isSpriteFrameName(this, "GJ_selectSongBtn_001.png");
        bool up = isSpriteFrameName(this, "edit_upBtn_001.png");
        bool down = isSpriteFrameName(this, "edit_downBtn_001.png");
        bool trash = isSpriteFrameName(this, "GJ_trashBtn_001.png");
        bool popup = (add || use || up || down || trash) && targetIs(m_pListener, "IconSelectLayer");
        bool row = (add || use || up || down || trash) && targetIs(m_pListener, "IconCell");

        if (!(popup && add) && !(row && (use || up || down || trash))) {
            CCMenuItemSpriteExtra::activate();
            finishDeletion(mod);

            return;
        }

        pendingDelete.reset();

        auto list = presets(mod);
        auto pairs = matchPairs(list);
        auto index = static_cast<size_t>(getTag());

        if (add) {
            auto pair = capturePair();
            {
                SelectPrimary selection;
                CCMenuItemSpriteExtra::activate();
            }

            auto after = presets(mod);

            if (after.size() == list.size() + 1) {
                pairs.push_back(std::move(pair));
                savePairs(after, pairs);
                showKitNotification("Both icon kits saved!", NotificationIcon::Success);
            }

            return;
        }

        if (index >= list.size()) {
            return CCMenuItemSpriteExtra::activate();
        }

        if (use) {
            auto before = sdi::kits::capture();
            {
                SelectPrimary selection;
                CCMenuItemSpriteExtra::activate();
            }

            if (applyPair(pairs[index])) {
                showKitNotification("Both icon kits applied!", NotificationIcon::Success);
            } else if (pairs[index].isNull()) {
                showKitNotification("P1 kit applied. P2 unchanged.", NotificationIcon::Info);
            } else {
                showKitNotification("P2 kit unavailable. P1 applied.", NotificationIcon::Warning);
            }

            sdi::kits::finishOperation(before);
            sdi::IconPresetApplied{}.send();

            return;
        }

        if (trash) {
            list.erase(list.begin() + index);
            pairs.erase(pairs.begin() + index);
            pendingDelete.emplace(std::move(list), std::move(pairs));
            CCMenuItemSpriteExtra::activate();
            finishDeletion(mod);

            return;
        }

        auto other = up ? index - 1 : index + 1;
        CCMenuItemSpriteExtra::activate();

        if (other >= list.size()) {
            return;
        }

        std::swap(list[index], list[other]);

        auto after = presets(mod);

        if (after == list) {
            std::swap(pairs[index], pairs[other]);
            savePairs(after, pairs);
        }
    }
};
