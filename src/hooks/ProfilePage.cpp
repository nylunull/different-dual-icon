#include "../core/KitStorage.hpp"
#include "../compatibility/MoreIcons.hpp"
#include <Geode/Geode.hpp>
#include <Geode/loader/Dispatch.hpp>
#include <Geode/modify/ProfilePage.hpp>

using namespace geode::prelude;

class $modify(MyProfilePage, ProfilePage) {
    struct Fields {
        WeakRef<CCNode> leftMenu;
        float leftMenuHeight = 0.f;
        float leftMenuPositionY = 0.f;
        bool secondPlayer = false;
    };

    static void onModify(auto &self) {
        (void)self.setHookPriorityAfterPost("ProfilePage::loadPageFromUserInfo", "geode.node-ids");
    }

    void updateIcons(CCNode *menu, bool secondPlayer) {
        struct Icon {
            char const *nodeID;
            IconType type;
        };

        static constexpr Icon icons[] = {
            { "player-icon", IconType::Cube },       { "player-ship", IconType::Ship },
            { "player-ball", IconType::Ball },       { "player-ufo", IconType::Ufo },
            { "player-wave", IconType::Wave },       { "player-robot", IconType::Robot },
            { "player-spider", IconType::Spider },   { "player-swing", IconType::Swing },
            { "player-jetpack", IconType::Jetpack },
        };

        auto gm = GameManager::get();
        auto kit = sdi::kits::loadEffective(secondPlayer ? sdi::KitSlot::P2 : sdi::KitSlot::P1);

        for (auto const &icon : icons) {
            auto node = menu -> getChildByID(icon.nodeID);

            if (!node) {
                continue;
            }

            auto player = findFirstChildRecursive<SimplePlayer>(node, [](auto *) { return true; });

            if (!player) {
                continue;
            }

            if (auto member = sdi::kits::frame(icon.type)) {
                player -> updatePlayerFrame(kit.*member, icon.type);
            }

            auto slot = secondPlayer ? sdi::KitSlot::P2 : sdi::KitSlot::P1;

            sdi::compatibility::renderCustomIcon(player, icon.type, sdi::kits::customIcon(slot, icon.type, true));

            auto palette = sdi::kits::resolvePalette(secondPlayer ? sdi::KitSlot::P2 : sdi::KitSlot::P1, icon.type);

            player -> setColor(gm -> colorForIdx(palette.primary));
            player -> setSecondColor(gm -> colorForIdx(palette.secondary));
            player -> enableCustomGlowColor(gm -> colorForIdx(palette.glowColor));
            player -> m_hasGlowOutline = palette.glow;
            player -> updateColors();
        }
    }

    void on2PToggle(CCObject *sender) {
        auto toggler = typeinfo_cast<CCMenuItemToggler *>(sender);
        auto leftMenu = m_mainLayer ? m_mainLayer -> getChildByID("left-menu") : nullptr;
        auto menu = m_mainLayer ? m_mainLayer -> getChildByID("player-menu") : nullptr;

        if (!toggler || !leftMenu || toggler -> getParent() != leftMenu || !menu) {
            return;
        }

        m_fields -> secondPlayer = !toggler -> isOn();

        updateIcons(menu, m_fields -> secondPlayer);
        Dispatch<ProfilePage *, bool>("nylunull.different_dual_icon/profile-appearance-v1").send(this, m_fields -> secondPlayer);
    }

    void loadPageFromUserInfo(GJUserScore *score) {
        ProfilePage::loadPageFromUserInfo(score);

        if (!m_ownProfile || !m_mainLayer) {
            return;
        }

        auto players = m_mainLayer -> getChildByID("player-menu");

        if (players) {
            updateIcons(players, m_fields -> secondPlayer);
        }

        auto menu = m_mainLayer -> getChildByID("left-menu");

        if (!menu) {
            return;
        }
        auto toggler = typeinfo_cast<CCMenuItemToggler *>(menu -> getChildByID("2p-toggler"_spr));

        if (!players && !toggler) {
            return;
        }

        auto previousMenu = m_fields -> leftMenu.lock();

        if (previousMenu.data() != menu) {
            m_fields -> leftMenu = menu;
            m_fields -> leftMenuHeight = menu -> getContentHeight();
            m_fields -> leftMenuPositionY = menu -> getPositionY();
        }
        auto originalHeight = m_fields -> leftMenuHeight;

        menu -> setContentHeight(originalHeight * 2.f);
        menu -> setPositionY(m_fields -> leftMenuPositionY - originalHeight / 2.f);

        if (toggler) {
            toggler -> toggle(m_fields -> secondPlayer);
            toggler -> setEnabled(players != nullptr);
            menu -> updateLayout();

            return;
        }

        if (!players) {
            return;
        }

        auto off = CircleButtonSprite::create(CCLabelBMFont::create("2P", "bigFont.fnt"), CircleBaseColor::Green, CircleBaseSize::Medium);

        auto on = CircleButtonSprite::create(CCLabelBMFont::create("2P", "bigFont.fnt"), CircleBaseColor::Cyan, CircleBaseSize::Medium);

        off -> setScale(0.7f);
        on -> setScale(0.7f);

        auto newToggler = CCMenuItemToggler::create(off, on, this, menu_selector(MyProfilePage::on2PToggle));

        newToggler -> setID("2p-toggler"_spr);
        newToggler -> toggle(m_fields -> secondPlayer);

        menu -> addChild(newToggler);
        menu -> updateLayout();
    }
};
