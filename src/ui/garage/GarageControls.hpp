#pragma once
#include <Geode/Geode.hpp>

namespace sdi::ui {
    void addCursorLabel(cocos2d::CCSprite *cursor, bool secondPlayer, std::string const &id);
    void animateGarageArrow(cocos2d::CCSprite *arrow, float direction);
}
