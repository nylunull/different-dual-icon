#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/NineSlice.hpp>

namespace sdi::ui::colors {
    using namespace geode::prelude;

    inline NineSlice *chip(CCSize size, ccColor3B color) {
        auto face = NineSlice::create("square02b_small.png", {}, {5.f, 5.f, 5.f, 5.f});

        if (!face) {
            return nullptr;
        }

        face -> setContentSize(size);
        face -> setColor(color);

        return face;
    }

    inline Button *textButton(CCNode *parent, CCPoint pos, CCSize size, const char *title, Button::ButtonCallback callback, CCLabelBMFont **caption = nullptr) {
        auto face = chip(size, {66, 65, 70});
        auto text = CCLabelBMFont::create(title, "bigFont.fnt");

        if (!face || !text) {
            return nullptr;
        }

        limitNodeSize(text, {size.width - 6.f, size.height - 4.f}, .38f, 0.f);
        text -> setPosition(size / 2.f);
        face -> addChild(text);

        if (caption) {
            *caption = text;
        }

        auto button = Button::createWithNode(face, std::move(callback));

        if (!button) {
            return nullptr;
        }

        button -> setPosition(pos);
        button -> setTouchPriority(-515);
        parent -> addChild(button);

        return button;
    }

    inline void styleSegment(Button *button, CCLabelBMFont *caption, bool selected) {
        if (button) {
            if (auto face = typeinfo_cast<NineSlice *>(button -> getDisplayNode())) {
                face -> setColor(selected ? ccc3(97, 96, 103) : ccc3(57, 57, 61));
            }
        }

        if (caption) {
            caption -> setColor(selected ? ccWHITE : ccc3(174, 173, 180));
        }
    }
}
