#pragma once
#include "../core/KitManagement.hpp"

namespace sdi::ui {
    void openDualIconTools(GJGarageLayer* garage, kits::KitHistory& history, IconType p2Mode);
    void offerInitialCopy();
    void showLinkedHint();
    cocos2d::CCSprite* linkSprite(float size);
}
