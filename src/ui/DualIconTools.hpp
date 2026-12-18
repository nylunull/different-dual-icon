#pragma once
#include "../core/KitManagement.hpp"

namespace sdi::ui {
using SelectGaragePreview = geode::Function<void(KitSlot, IconType)>;

void openDualIconTools(GJGarageLayer *garage, kits::KitHistory &history, IconType p2Mode,
                       SelectGaragePreview selectPreview);
void offerInitialCopy();
void showLinkedHint();
cocos2d::CCSprite *linkSprite(float size);
} // namespace sdi::ui
