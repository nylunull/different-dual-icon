#pragma once
#include <Geode/ui/Notification.hpp>

inline void showKitNotification(geode::ZStringView message, geode::NotificationIcon icon) {
    auto duration = icon == geode::NotificationIcon::Warning ? 3.f : 1.5f;

    if (auto notification = geode::Notification::create(message, icon, duration)) {
        notification -> show();
    }
}
