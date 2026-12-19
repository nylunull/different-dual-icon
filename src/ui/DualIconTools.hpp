#pragma once
#include "../core/KitManagement.hpp"

namespace sdi::ui {
    using SelectGaragePreview = geode::Function<void(KitSlot, IconType)>;

    void openDualIconTools(GJGarageLayer *garage, kits::KitHistory &history, SelectGaragePreview selectPreview);

    void offerInitialCopy();

    void showLinkedHint();

    cocos2d::CCSprite *linkSprite(float size);
}
