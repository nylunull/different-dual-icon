#include "Notifications.hpp"
#include "../core/KitStorage.hpp"
#include <Geode/loader/SettingV3.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

$on_mod(Loaded) {
    ButtonSettingPressedEventV3(Mod::get(), "copy-p1-to-p2").listen([](std::string_view button) {
        bool fullKit = button == "full";
        if (!fullKit && button != "colors") return;

        createQuickPopup(
            fullKit ? "Copy P1 Kit to P2?" : "Copy P1 Colors to P2?",
            fullKit ? "Replace P2's saved icons, colors, glow and effects with P1's kit?"
                    : "Replace P2's saved colors and glow with P1's? P2 keeps its icons and effects.",
            "Cancel", "Copy", [fullKit](FLAlertLayer*, bool confirmed) {
                if (!confirmed) return;
                using namespace sdi::kits;
                auto p1 = load(sdi::KitSlot::P1);
                if (fullKit) {
                    save(sdi::KitSlot::P2, p1);
                } else {
                    write(sdi::KitSlot::P2, primary, p1.primary);
                    write(sdi::KitSlot::P2, secondary, p1.secondary);
                    write(sdi::KitSlot::P2, glowColor, p1.glowColor);
                    write(sdi::KitSlot::P2, glow, p1.glow);
                }
                AppearanceChanged{}.send();
                showKitNotification(fullKit ? "P1 kit copied to P2." : "P1 colors and glow copied to P2.",
                    NotificationIcon::Success);
            });
    }).leak();
}
