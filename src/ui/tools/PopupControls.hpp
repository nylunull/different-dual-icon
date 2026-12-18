#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/Style.hpp>

namespace sdi::ui::tools {
    using namespace geode::prelude;

    class ToolsPopup : public GeodePopup {
    protected:
        ccColor3B secondaryText() const {
            return isGeodeTheme() ? ccColor3B{187, 179, 207} : ccColor3B{255, 222, 180};
        }

        NineSlice *panel(CCSize size, unsigned char opacity) {
            auto shape = NineSlice::create("square02b_small.png", {}, {7.f, 7.f, 7.f, 7.f});

            if (!shape) {
                return nullptr;
            }

            shape -> setContentSize(size);
            shape -> setColor({0, 0, 0});
            shape -> setOpacity(opacity);

            return shape;
        }

        CCLabelBMFont *label(CCNode *parent, char const *text, CCPoint pos, float scale, bool left = false) {
            auto node = CCLabelBMFont::create(text, "bigFont.fnt");

            if (left) {
                node -> setAnchorPoint({0.f, 0.5f});
            }

            node -> setPosition(pos);
            node -> setScale(scale);
            parent -> addChild(node);

            return node;
        }

        Button *control(CCNode *parent, CCNode *face, CCPoint position, CCSize limit, char const *id, Button::ButtonCallback callback, bool scrollable = false) {

            if (!parent || !face) {
                return nullptr;
            }

            limitNodeSize(face, limit, 1.f, 0.f);

            auto button = Button::createWithNode(face, std::move(callback));

            if (!button) {
                return nullptr;
            }

            button -> setContentSize(face -> getScaledContentSize());
            face -> setPosition(button -> getContentSize() / 2.f);
            button -> setID(fmt::format("{}/{}", Mod::get() -> getID(), id));
            button -> setPosition(position);
            button -> setScaleMultiplier(1.04f);

            if (scrollable) {
                button -> setSwallowTouches(false);
            }

            parent -> addChild(button);

            return button;
        }

        Button *textButton(CCNode *parent, char const *text, CCPoint position, CCSize size, GeodeButtonSprite style, char const *id, Button::ButtonCallback callback, bool scrollable = false, bool gold = false) {
            auto texture = getGeodeButtonSpriteName(style);
            auto face = ButtonSprite::create(text, static_cast<int>(size.width), true, gold ? "goldFont.fnt" : "bigFont.fnt", texture.c_str(), size.height, scrollable ? 0.65f : 0.76f);

            return control(parent, face, position, size, id, std::move(callback), scrollable);
        }

        Button *actionButton(CCNode *parent, char const *text, char const *iconName, CCPoint position, CCSize size, GeodeButtonSprite style, char const *id, Button::ButtonCallback callback, bool scrollable = false) {
            auto frame = iconName ? CCSpriteFrameCache::get() -> spriteFrameByName(iconName) : nullptr;
            auto icon = frame ? CCSprite::createWithSpriteFrame(frame) : nullptr;
            auto face = createGeodeButton(icon, text, style);

            if (!face || !face -> getBg() || !face -> getLabel()) {
                return nullptr;
            }

            auto bounds = face -> getContentSize();

            // Keep Geode's icon and label layout centered in a shared button size.
            auto width = size.width * bounds.height / size.height;
            auto shift = (width - bounds.width) / 2.f;

            face -> setContentSize({width, bounds.height});

            auto background = face -> getBg();

            background -> setContentSize(face -> getContentSize() / background -> getScale());
            background -> setPosition(face -> getContentSize() / 2.f);
            face -> getLabel() -> setPositionX(face -> getLabel() -> getPositionX() + shift);

            if (icon) {
                icon -> setPositionX(icon -> getPositionX() + shift);
            }

            return control(parent, face, position, size, id, std::move(callback), scrollable);
        }
    };
}
