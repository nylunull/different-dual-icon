#pragma once

class CCMenuItemSpriteExtra;
namespace cocos2d { class CCObject; }

namespace sdi::compatibility {
    bool applyExternalIconAction(CCMenuItemSpriteExtra *button, cocos2d::CCObject *target, void (*activate)(CCMenuItemSpriteExtra *));
}
