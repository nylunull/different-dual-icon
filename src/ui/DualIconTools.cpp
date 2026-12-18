#include "DualIconTools.hpp"
#include "tools/DualIconToolsPopup.hpp"
#include "Notifications.hpp"
#include <algorithm>

using namespace geode::prelude;

void sdi::ui::openDualIconTools(GJGarageLayer *garage, kits::KitHistory &history, IconType p2Mode, SelectGaragePreview selectPreview) {
    if (auto popup = tools::DualIconTools::create(garage, history, p2Mode, std::move(selectPreview))) {
        popup -> show();
    }
}

void sdi::ui::showLinkedHint() {
    showKitNotification("Tap the chain to unlink this option from P1.", NotificationIcon::Info);
}

CCSprite *sdi::ui::linkSprite(float size) {
    auto cache = CCSpriteFrameCache::get();
    auto frame = cache -> spriteFrameByName("gj_linkBtn_001.png");

    if (!frame) {
        frame = cache -> spriteFrameByName("d_link_01_001.png");
    }

    if (!frame) {
        return nullptr;
    }

    auto sprite = CCSprite::createWithSpriteFrame(frame);
    auto bounds = sprite -> getContentSize();

    sprite -> setScale(size / std::max(bounds.width, bounds.height));

    return sprite;
}
