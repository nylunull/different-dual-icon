#pragma once

#include <Geode/Geode.hpp>
#include <string>

namespace sdi::compatibility {
    bool moreIconsAvailable();
    bool isCustomIconButton(cocos2d::CCNode *node);
    bool hasCustomIcon(cocos2d::CCNode *node);
    bool customIconAvailable(IconType type, std::string const &name);

    std::string customIconName(cocos2d::CCNode *node, IconType type);
    std::string primaryCustomIcon(IconType type);

    bool setPrimaryCustomIcon(IconType type, std::string const &name);

    void renderCustomIcon(SimplePlayer *player, IconType type, std::string const &name);
    void renderCustomIcon(PlayerObject *player, IconType type, std::string const &name);
}
