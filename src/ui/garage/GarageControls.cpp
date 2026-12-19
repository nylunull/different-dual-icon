#include "GarageControls.hpp"

namespace sdi::ui {
    using namespace geode::prelude;

    void addCursorLabel(CCSprite *cursor, bool secondPlayer, std::string const &id) {
        auto label = CCLabelBMFont::create(secondPlayer ? "P2" : "P1", "bigFont.fnt");

        if (!label) {
            return;
        }

        auto color = secondPlayer ? ccColor3B {0, 255, 255} : ccColor3B {255, 255, 0};
        auto x = secondPlayer ? cursor -> getContentWidth() - 2.5f : 2.5f;

        label -> setScale(0.3f);
        label -> setAnchorPoint({secondPlayer ? 1.f : 0.f, 1.f});
        label -> setColor(color);
        label -> setID(id);

        cursor -> addChild(label);

        label -> setPosition({x, cursor -> getContentHeight() - 1.f});
    }

    void animateGarageArrow(CCSprite *arrow, float direction) {
        auto actions = CCArray::create();
        actions -> addObject(CCMoveBy::create(0.5, {direction, 0.f}));
        actions -> addObject(CCMoveBy::create(0.5, {-direction, 0.f}));

        arrow -> runAction(CCRepeatForever::create(CCSequence::create(actions)));
    }
}
