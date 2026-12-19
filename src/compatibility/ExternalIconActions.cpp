#include <Geode/Geode.hpp>
#include "ExternalIconActions.hpp"
#include "../core/KitManagement.hpp"
#include "ExternalIconSelection.hpp"

using namespace geode::prelude;

namespace sdi::compatibility {
    namespace {
        using namespace sdi::kits;
        using Selection = ExternalIconSelection;

        bool loaded(std::string_view id, VersionInfo version) {
            auto mod = Loader::get() -> getLoadedMod(id);
            return mod && mod -> getVersion() == version;
        }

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

        void sync(KitPair const &before, Selection selected) {
            auto primary = load(KitSlot::P1);
            auto secondary = applyExternalSelection(before.p1, primary, before.p2, selected, false);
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

            if (secondary != before.p2) {
                save(KitSlot::P2, secondary);
            }

            finishOperation(before);
        }
    }

    bool applyExternalIconAction(CCMenuItemSpriteExtra *button, CCObject *target, void (*activate)(CCMenuItemSpriteExtra *)) {
        if (!button || !target || button -> getID() != "randomize-button" ||
            geode::cocos::getObjectName(target) != "BIRSelectPopup" ||
            !loaded("hiimjustin000.better_icon_randomizer", VersionInfo(1, 5, 8)) ||
            !loaded("hiimjustin000.icon_randomizer_api", VersionInfo(3, 0, 2))) {
            return false;
        }

        Selection selected;
        readRandomizerSelection(typeinfo_cast<CCNode *>(target), selected);

        auto before = capture();
        activate(button);
        sync(before, selected);

        return true;
    }
}