#include "../gameplay/AnimatedIcons.hpp"
#include <Geode/modify/GJRobotSprite.hpp>

using namespace geode::prelude;

class $modify(SDIAnimatedSprite, GJRobotSprite) {
    bool init(int frame, std::string animationName) {
        if (auto request = sdi::AnimatedIconRequest::current) {

            if ((request -> type == IconType::Robot && animationName == "Robot") || (request -> type == IconType::Spider && animationName == "Spider")) {
                frame = request -> frame;
            }
        }

        if (!GJRobotSprite::init(frame, std::move(animationName))) {
            return false;
        }

        sdi::rememberAnimatedFrame(this, frame);

        return true;
    }

    void updateFrame(int frame) {
        GJRobotSprite::updateFrame(frame);
        sdi::rememberAnimatedFrame(this, frame);
    }
};
