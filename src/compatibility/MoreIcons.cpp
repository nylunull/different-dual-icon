#include "MoreIcons.hpp"
#include <Geode/loader/Dispatch.hpp>
#include <Geode/binding/CCPartAnimSprite.hpp>
#include <cstring>

#ifdef _MSC_VER
class __single_inheritance IconInfo;
#else
class IconInfo;
#endif

using namespace geode::prelude;

namespace sdi::compatibility {
    namespace {
        constexpr auto modID = "hiimjustin000.more_icons";
        constexpr auto infoKey = "hiimjustin000.more_icons/info";

        template <class Signature>

        auto api(std::string_view action) {
            return geode::geode_internal::callEventExportListener<Signature>(std::string(modID) + "/" + std::string(action));
        }

        std::string nameOf(IconInfo *info) {
            if (!info) {
                return {};
            }

            auto getName = api<std::string const &(IconInfo::*)() const>("IconInfo::getName");

            return getName ? getName(info) : std::string{};
        }

        bool hasFrame(std::string const &prefix, std::string_view layer = {}) {
            // More Icons registers these frames at runtime.
            auto frameName = fmt::format("{}{}_001.png", prefix, layer);
            auto cache = CCSpriteFrameCache::sharedSpriteFrameCache();
            auto frame = cache ? cache -> spriteFrameByName(frameName.c_str()) : nullptr;

            return frame && !frame -> isUsingFallback();
        }

        bool loadFrames(IconInfo *info, int requestID) {
            auto load = api<CCTexture2D *(*)(IconInfo *, int)>("loadIcon");

            return load && load(info, requestID);
        }

        std::string prefixFor(IconType type, std::string const &name) {
            constexpr std::array<std::string_view, 9> keys{
                "icon", "ship", "ball", "ufo", "wave", "robot", "spider", "swing", "jetpack",
            };

            auto index = static_cast<size_t>(type);

            return index < keys.size() ? fmt::format("{}/{}_{}", modID, keys[index], name) : std::string{};
        }

        bool staticFramesReady(std::string const &prefix, IconType type) {
            return !prefix.empty() && hasFrame(prefix) && hasFrame(prefix, "_2") && hasFrame(prefix, "_glow") && (type != IconType::Ufo || hasFrame(prefix, "_3"));
        }

        bool animatedFramesReady(GJRobotSprite *sprite, std::string const &prefix) {
            if (!sprite || prefix.empty() || !sprite -> m_paSprite || !sprite -> m_secondArray ||
                !sprite -> m_glowSprite || !sprite -> m_headSprite) {
                    return false;
            }

            auto parts = sprite -> m_paSprite -> m_spriteParts;
            auto glow = sprite -> m_glowSprite -> getChildren();

            if (!parts || !glow || parts -> count() > sprite -> m_secondArray -> count() ||
                parts -> count() > glow -> count()) {
                    return false;
            }

            for (size_t i = 0; i < parts -> count(); ++i) {
                auto part = typeinfo_cast<CCSprite *>(parts -> objectAtIndex(i));
                if (!part) {
                    return false;
                }

                auto partName = fmt::format("{}_{:02}", prefix, part -> getTag());

                if (!hasFrame(partName) || (sprite -> m_secondArray -> objectAtIndex(i) && !hasFrame(partName, "_2")) ||
                    (glow -> objectAtIndex(i) && !hasFrame(partName, "_glow"))) {
                    return false;
                }

                if (part == sprite -> m_headSprite && !sprite -> m_extraSprite && !hasFrame(partName, "_extra")) {
                    return false;
                }
            }

            return parts -> count() != 0;
        }

        IconInfo *findIcon(IconType type, std::string const &name) {
            if (name.empty()) {
                return nullptr;
            }

            auto getIcon = api<IconInfo *(*)(std::string_view, IconType)>("getIcon");
            return getIcon ? getIcon(name, type) : nullptr;
        }
    }

    bool moreIconsAvailable() {
        auto mod = Loader::get() -> getLoadedMod(modID);

        return mod && mod -> getVersion() == VersionInfo(3, 0, 2);
    }

    bool isCustomIconButton(CCNode *node) {
        return node && node -> getUserObject(infoKey);
    }

    namespace {
        IconInfo *nodeInfo(CCNode *node) {
            if (!moreIconsAvailable() || !node) {
                return nullptr;
            }

            auto wrapper = node -> getUserObject(infoKey);

            if (!wrapper || geode::cocos::getObjectName(wrapper) != "IconWrapper") {
                return nullptr;
            }

            // Matches More Icons 3.0.2's public getNodeInfo helper.
            IconInfo *info = nullptr;
            std::memcpy(&info, reinterpret_cast<char const *>(wrapper) + sizeof(CCObject), sizeof(info));
            return info;
        }
    }

    bool hasCustomIcon(CCNode *node) {
        return nodeInfo(node) != nullptr;
    }

    std::string customIconName(CCNode *node, IconType type) {
        auto info = nodeInfo(node);
        auto name = nameOf(info);

        return info && findIcon(type, name) == info ? name : std::string{};
    }

    bool customIconAvailable(IconType type, std::string const &name) {
        return !name.empty() && moreIconsAvailable() && findIcon(type, name);
    }

    std::string primaryCustomIcon(IconType type) {
        if (!moreIconsAvailable()) {
            return {};
        }

        auto activeIcon = api<IconInfo *(*)(IconType, bool)>("activeIcon");

        return activeIcon ? nameOf(activeIcon(type, false)) : std::string{};
    }

    bool setPrimaryCustomIcon(IconType type, std::string const &name) {
        if (!moreIconsAvailable()) {
            return false;
        }

        auto setIcon = api<IconInfo *(*)(IconInfo *, IconType, bool)>("setIcon");
        auto info = findIcon(type, name);

        if (!setIcon || (!name.empty() && !info)) {
            return false;
        }

        setIcon(info, type, false);
        return true;
    }

    void renderCustomIcon(SimplePlayer *player, IconType type, std::string const &name) {
        if (!player || !player -> m_firstLayer || !player -> m_secondLayer || !player -> m_outlineSprite ||
            !player -> m_birdDome || !player -> m_detailSprite || name.empty() || !moreIconsAvailable()) {
            return;
        }

        auto info = findIcon(type, name);
        auto update = api<void (*)(SimplePlayer *, IconInfo *)>("updateSimplePlayer");

        if (!info || !update || !loadFrames(info, player -> m_iconRequestID)) {
            return;
        }

        auto prefix = prefixFor(type, name);

        if (!staticFramesReady(prefix, type)) {
            return;
        }

        if (type == IconType::Robot || type == IconType::Spider) {
            GJRobotSprite *sprite = type == IconType::Robot ? player -> m_robotSprite : player -> m_spiderSprite;
            if (!animatedFramesReady(sprite, prefix)) {
                return;
            }
        }

        update(player, info);
    }

    void renderCustomIcon(PlayerObject *player, IconType type, std::string const &name) {
        if (!player || !player -> isVanillaPlayer() || !moreIconsAvailable() || name.empty()) {
            return;
        }

        if ((type == IconType::Robot && (!player -> m_robotSprite || !player -> m_robotBatchNode)) ||
            (type == IconType::Spider && (!player -> m_spiderSprite || !player -> m_spiderBatchNode))) {
            return;
        }

        bool vehicle = type == IconType::Ship || type == IconType::Ufo || type == IconType::Jetpack;

        if ((vehicle && (!player -> m_vehicleSprite || !player -> m_vehicleSpriteSecondary || !player -> m_vehicleGlow || !player -> m_vehicleSpriteWhitener)) || (type == IconType::Ufo && !player -> m_birdVehicle) || (!vehicle && (!player -> m_iconSprite || !player -> m_iconSpriteSecondary || !player -> m_iconGlow || !player -> m_iconSpriteWhitener))) {
            return;
        }

        auto info = findIcon(type, name);
        auto update = api<void (*)(PlayerObject *, IconInfo *)>("updatePlayerObject");

        if (!info || !update) {
            return;
        }

        // Rebinding the parts of an already skinned animation can interrupt
        // its running pose during a portal or checkpoint refresh.
        GJRobotSprite *animated = type == IconType::Robot ? player -> m_robotSprite :
                                 type == IconType::Spider ? player -> m_spiderSprite : nullptr;
        if (animated && nodeInfo(animated) == info) {
            return;
        }

        auto prefix = prefixFor(type, name);
        auto request = animated ? animated -> m_iconRequestID : player -> m_iconRequestID;

        if (!loadFrames(info, request) || (animated ? !animatedFramesReady(animated, prefix) : !staticFramesReady(prefix, type))) {
            return;
        }

        update(player, info);
    }
}
