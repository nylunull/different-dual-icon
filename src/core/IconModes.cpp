#include "KitStorage.hpp"

namespace sdi::kits {
    Field<int> const *iconField(IconType type) {
        switch (type) {
            case IconType::Cube:
                return &cube;
            case IconType::Ship:
                return &ship;
            case IconType::Ball:
                return &ball;
            case IconType::Ufo:
                return &ufo;
            case IconType::Wave:
                return &wave;
            case IconType::Robot:
                return &robot;
            case IconType::Spider:
                return &spider;
            case IconType::Swing:
                return &swing;
            case IconType::Jetpack:
                return &jetpack;
            default:
                return nullptr;
        }
    }

    int IconKit::*frame(IconType type) {
        auto field = iconField(type);

        return field ? field -> member : nullptr;
    }
}
