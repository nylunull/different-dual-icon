#include <Geode/Geode.hpp>
#include "ExternalIconActions.hpp"
#include "../core/KitManagement.hpp"
#include "ExternalIconSelection.hpp"

using namespace geode::prelude;

namespace sdi::compatibility {
    namespace {
        using namespace sdi::kits;

        bool loaded(std::string_view id, VersionInfo version) {
            auto mod = Loader::get() -> getLoadedMod(id);
            return mod && mod -> getVersion() == version;
        }

        using Selection = ExternalIconSelection;

        void readRandomizerSelection(CCNode *node, Selection &selection) {
            if (!node) {
                return;
            }

            if (auto toggle = typeinfo_cast<CCMenuItemToggler *>(node)) {
                auto tag = toggle -> getTag();

                std::string_view id = toggle -> getID();

                if (tag >= 0 && tag < static_cast<int>(selection.size()) && id.ends_with("-toggle") && !id.starts_with("all-")) {
                    selection.set(tag, toggle -> isOn());
                }
            }

            if (auto children = node -> getChildren()) {
                for (auto child : CCArrayExt<CCNode *>(children)) {
                    readRandomizerSelection(child, selection);
                }
            }
        }

        constexpr std::array<std::string_view, 14> copyPlusIDs{
            "Col1", "Col2", "Col3", "Glow", "icon", "ship", "jetpack", "ball",
            "bird", "dart", "robot", "spider", "swing", "explosion",
        };

        constexpr std::array copyPlusFields{0, 1, 2, 3, 4, 5, 12, 6, 7, 8, 9, 10, 11, 13};

        struct CopyPlusState {
            WeakRef<CCNode> popup;
            Selection toggledOff;
        };

        CopyPlusState copyPlusState;

        std::optional<size_t> copyPlusField(CCMenuItemSpriteExtra *button) {
            auto index = static_cast<size_t>(button -> getTag());

            if (index < copyPlusIDs.size() && button -> getID() == copyPlusIDs[index]) {
                return copyPlusFields[index];
            }

            return std::nullopt;
        }

        void readCopyPlusSelection(CCNode *node, Selection &selected) {
            if (auto button = typeinfo_cast<CCMenuItemSpriteExtra *>(node)) {
                if (auto field = copyPlusField(button); field && button -> isEnabled()) {
                    selected.set(*field, !copyPlusState.toggledOff.test(*field));
                }
            }

            if (auto children = node -> getChildren()) {
                for (auto child : CCArrayExt<CCNode *>(children)) {
                    readCopyPlusSelection(child, selected);
                }
            }
        }

        void sync(KitPair const &before, Selection selected, bool copy) {
            auto primary = load(KitSlot::P1);
            auto secondary = applyExternalSelection(before.p1, primary, before.p2, selected, copy);

            if (copy) {
                for (size_t i = 0; i < externalIconFields.size(); ++i) {
                    auto field = externalIconFields[i];

                    if (selected.test(i + 4) || primary.*field != before.p1.*field) {
                        setCustomIcon(KitSlot::P1, customIconTypes[i], {});
                    }
                }
            }

            if (!copy) {
                auto mode = garagePreviewMode(KitSlot::P1);
                auto index = static_cast<size_t>(mode);

                if (modeColorsEnabled()) {
                    auto previousPalettes = primary.palettes;
                    applyRandomizedModeColors(primary, secondary, selected, index);

                    if (primary.palettes != previousPalettes) {
                        saveModePalettes(KitSlot::P1, primary.palettes);
                    }
                }

                if (selected.test(index + 4)) {
                    setP2PreviewMode(mode);
                }
            }

            if (secondary != before.p2) {
                save(KitSlot::P2, secondary);
            }

            finishOperation(before);
        }
    }

    bool applyExternalIconAction(CCMenuItemSpriteExtra *button, CCObject *target, void (*activate)(CCMenuItemSpriteExtra *)) {
        if (!target || !button) {
            return false;
        }

        std::string_view id = button -> getID();

        if (!id.empty() && id != "randomize-button" && id != "hbg1010.iconsteal/Copy-icons" &&
            !copyPlusField(button)) {
            return false;
        }

        auto targetName = geode::cocos::getObjectName(target);

        Selection selected;

        bool copy = false;

        if (id == "randomize-button" && targetName == "BIRSelectPopup" &&
            loaded("hiimjustin000.better_icon_randomizer", VersionInfo(1, 5, 8)) &&
            loaded("hiimjustin000.icon_randomizer_api", VersionInfo(3, 0, 2))) {
            readRandomizerSelection(typeinfo_cast<CCNode *>(target), selected);
        } else if (id == "hbg1010.iconsteal/Copy-icons" &&
                   loaded("hbg1010.iconsteal", VersionInfo(1, 2, 0))) {
            copy = true;
            auto mod = Loader::get() -> getLoadedMod("hbg1010.iconsteal");

            if (!mod -> getSettingValue<bool>("unlocked")) {
                for (size_t i = 0; i <= 13; ++i) {
                    selected.set(i);
                }
            }
        } else if (targetName == "CopyPlusPopup" && loaded("hbg1010.iconsteal", VersionInfo(1, 2, 0))) {
            auto popup = typeinfo_cast<CCNode *>(target);

            if (!popup) {
                return false;
            }

            if (copyPlusState.popup.lock().data() != popup) {
                copyPlusState = {popup, {}};
            }

            if (auto field = copyPlusField(button); field && button -> isEnabled()) {
                copyPlusState.toggledOff.flip(*field);
                return false;
            }

            auto parent = button -> getParent();

            if (parent && parent -> getID() == "hbg1010.iconsteal/refresh-menu") {
                copyPlusState.toggledOff.reset();
                return false;
            }

            if (!id.empty() || !typeinfo_cast<ButtonSprite *>(button -> getNormalImage())) {
                return false;
            }

            copy = true;

            readCopyPlusSelection(popup, selected);
        } else {
            return false;
        }

        auto before = capture();

        activate(button);

        sync(before, selected, copy);

        return true;
    }
}
