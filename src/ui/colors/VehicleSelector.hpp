#pragma once
#include <Geode/Geode.hpp>
#ifdef GEODE_IS_DESKTOP
#include <Geode/cocos/robtop/mouse_dispatcher/CCMouseDispatcher.h>

namespace sdi::ui {
    using namespace geode::prelude;

    class VehicleMouseTarget final : public CCNode, public CCMouseDelegate {
    public:
        static VehicleMouseTarget *create(geode::Function<void()> onRightClick) {
            auto target = new VehicleMouseTarget;

            if (!target -> init()) {
                delete target;

                return nullptr;
            }

            target -> m_onRightClick = std::move(onRightClick);
            target -> autorelease();

            return target;
        }

        void onEnter() override {
            CCNode::onEnter();
            CCMouseDispatcher::get() -> addDelegate(this);
        }

        void onExit() override {
            CCMouseDispatcher::get() -> removeDelegate(this);
            CCNode::onExit();
        }

        bool rightClick(float x, float y) override {
            if (!geode::cocos::nodeIsVisible(this)) {
                return false;
            }

            CCRect bounds{0.f, 0.f, getContentWidth(), getContentHeight()};

            if (!bounds.containsPoint(convertToNodeSpace({x, y}))) {
                return false;
            }

            m_onRightClick();

            return true;
        }

    private:
        geode::Function<void()> m_onRightClick;
    };
}
#endif
