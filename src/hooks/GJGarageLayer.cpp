#include "Macros.hpp"
#include "../compatibility/IconSave.hpp"
#include "../compatibility/CompatibilityManager.hpp"
#include "../core/KitStorage.hpp"
#include "../ui/Notifications.hpp"
#include <Geode/Geode.hpp>
#include <Geode/modify/GJGarageLayer.hpp>

using namespace geode::prelude;

class $modify(MyGarageLayer, GJGarageLayer) {
    struct Fields {
        CCSprite* arrow1 = nullptr;
        CCSprite* arrow2 = nullptr;
        SimplePlayer* player2 = nullptr;

        CCSprite* m_cursor3 = nullptr;
        CCSprite* m_cursor4 = nullptr;
        geode::comm::ListenerHandle iconPresetListener;
        geode::comm::ListenerHandle appearanceListener;
        CCLabelBMFont* p1Label = nullptr;
        CCLabelBMFont* p2Label = nullptr;
    };

    static void onModify(auto& self) {
        (void)self.setHookPriorityAfterPost("GJGarageLayer::init", "geode.node-ids");
        (void)self.setHookPriority("GJGarageLayer::onSelect", Priority::Replace);
        (void)self.setHookPriority("GJGarageLayer::onSpecial", Priority::Replace);
    }

    CCMenu* firstPageMenu(ListButtonBar* bar) {
        if (!bar || !bar->m_pages || bar->m_pages->count() == 0) return nullptr;
        auto page = typeinfo_cast<CCNode*>(bar->m_pages->objectAtIndex(0));
        return page ? page->getChildByType<CCMenu>(0) : nullptr;
    }

    void updateExplodeToggle(bool explode) {
        auto menu = m_iconSelection ? m_iconSelection->getChildByType<CCMenu>(0) : nullptr;
        if (auto toggler = menu ? menu->getChildByType<CCMenuItemToggler>(0) : nullptr) {
            toggler->toggle(!explode);
        }
    }

    void on2PToggle(CCObject* sender) {
        bool secondPlayer = static_cast<CCNode*>(sender)->getID() == "player2-button"_spr;
        SDI_SET_VALUE(bool, "2pselected", secondPlayer);
        updateKitCursors(secondPlayer);
        m_fields->arrow1->setVisible(!secondPlayer);
        m_fields->arrow2->setVisible(secondPlayer);
        if (auto label = m_fields->p1Label) label->setOpacity(secondPlayer ? 155 : 255);
        if (auto label = m_fields->p2Label) label->setOpacity(secondPlayer ? 255 : 155);
    }

    void updateKitCursors(bool secondPlayer) {
        auto GM = GameManager::get();
        auto winSize = CCDirector::get()->getWinSize();

        auto menu = firstPageMenu(m_iconSelection);
        CCMenu* menu2 = nullptr;
        if (m_iconType == IconType::Special && m_iconSelection)
            menu2 = firstPageMenu(m_iconSelection->getChildByType<ListButtonBar>(0));

        if (secondPlayer) {

            int tag = 0;
            int tag2 = 0;

            switch (m_iconType) {
                case IconType::Cube:
                    tag = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::cube);
                    break;
                case IconType::Ship:
                    tag = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::ship);
                    break;
                case IconType::Ball:
                    tag = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::ball);
                    break;
                case IconType::Ufo:
                    tag = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::ufo);
                    break;
                case IconType::Wave:
                    tag = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::wave);
                    break;
                case IconType::Robot:
                    tag = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::robot);
                    break;
                case IconType::Spider:
                    tag = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::spider);
                    break;
                case IconType::Swing:
                    tag = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::swing);
                    break;
                case IconType::Jetpack:
                    tag = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::jetpack);
                    break;
                case IconType::Special:
                    tag = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::trail);
                    tag2 = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::shipFire);
                    break;
                case IconType::DeathEffect:
                    tag = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::deathEffect);
                    if (SDI_GET_VALUE(bool, "2pselected", false)) {
                        updateExplodeToggle(sdi::kits::read(sdi::KitSlot::P2, sdi::kits::explode));
                    }
                    break;
                default:
                    break;
            }

            if (menu) {
                if (auto child = menu->getChildByTag(tag)) {
                    m_fields->m_cursor3->setVisible(true);
                    m_fields->m_cursor3->setPosition({child->getPositionX() + winSize.width/2, child->getPositionY() + winSize.height/2});
                }
                else m_fields->m_cursor3->setVisible(false);
            }

            if (menu2) {
                if (auto child = menu2->getChildByTag(tag2)) {
                    m_fields->m_cursor4->setVisible(true);
                    m_fields->m_cursor4->setPosition({child->getPositionX() + winSize.width/2, child->getPositionY() + winSize.height/2});
                }
                else m_fields->m_cursor4->setVisible(false);
            }

        } else {
            int tag = 0;
            int tag2 = 0;

            switch (m_iconType) {
                case IconType::Cube:
                    tag = GM->getPlayerFrame();
                    break;
                case IconType::Ship:
                    tag = GM->getPlayerShip();
                    break;
                case IconType::Ball:
                    tag = GM->getPlayerBall();
                    break;
                case IconType::Ufo:
                    tag = GM->getPlayerBird();
                    break;
                case IconType::Wave:
                    tag = GM->getPlayerDart();
                    break;
                case IconType::Robot:
                    tag = GM->getPlayerRobot();
                    break;
                case IconType::Spider:
                    tag = GM->getPlayerSpider();
                    break;
                case IconType::Swing:
                    tag = GM->getPlayerSwing();
                    break;
                case IconType::Jetpack:
                    tag = GM->getPlayerJetpack();
                    break;
                case IconType::Special:
                    tag = GM->getPlayerStreak();
                    tag2 = GM->getPlayerShipFire();
                    break;
                case IconType::DeathEffect:
                    tag = GM->getPlayerDeathEffect();
                    if (!SDI_GET_VALUE(bool, "2pselected", false)) {
                        updateExplodeToggle(GM->getGameVariable("0153"));
                    }
                    break;
                default:
                    break;
            }

            if (menu) {
                if (auto child = menu->getChildByTag(tag)) {
                    m_cursor1->setVisible(true);
                    m_cursor1->setPosition({child->getPositionX() + winSize.width/2, child->getPositionY() + winSize.height/2});
                }
                else m_cursor1->setVisible(false);
            }

            if (menu2) {
                if (auto child = menu2->getChildByTag(tag2)) {
                    m_cursor2->setVisible(true);
                    m_cursor2->setPosition({child->getPositionX() + winSize.width/2, child->getPositionY() + winSize.height/2});
                }
                else m_cursor2->setVisible(false);
            }

        }
    }

    void refreshKitPreview(bool secondPlayer) {
        auto current = sdi::kits::loadEffective(secondPlayer ? sdi::KitSlot::P2 : sdi::KitSlot::P1);
        auto gm = GameManager::get();
        auto preview = secondPlayer ? m_fields->player2 : m_playerObject;
        if (!preview) return;
        auto mode = secondPlayer ? SDI_GET_VALUE(int64_t, "lastmode", 0) : static_cast<int64_t>(gm->m_playerIconType);
        if (mode >= 0 && mode <= static_cast<int>(IconType::Jetpack)) {
            auto type = static_cast<IconType>(mode);
            if (auto member = sdi::kits::frame(type)) preview->updatePlayerFrame(current.*member, type);
        }
        preview->setColor(gm->colorForIdx(current.primary));
        preview->setSecondColor(gm->colorForIdx(current.secondary));
        preview->enableCustomGlowColor(gm->colorForIdx(current.resolvedGlowColor()));
        preview->m_hasGlowOutline = current.glow;
        preview->updateColors();
        updateKitCursors(secondPlayer);
    }

    void swap2PKit(CCObject* sender) {
        auto p1 = sdi::kits::load(sdi::KitSlot::P1);
        auto p2 = sdi::kits::load(sdi::KitSlot::P2);
        sdi::kits::save(sdi::KitSlot::P1, p2);
        sdi::kits::save(sdi::KitSlot::P2, p1);

        refreshKitPreview(false);
        refreshKitPreview(true);
        showKitNotification("P1 and P2 kits swapped!", NotificationIcon::Success);
    }

    void onSpecial(CCObject* sender) {
        if (SDI_GET_VALUE(bool, "2pselected", false)) {
            sdi::kits::write(sdi::KitSlot::P2, sdi::kits::explode, static_cast<CCMenuItemToggler*>(sender)->isOn());
        } else {
            GJGarageLayer::onSpecial(sender);
        }
    }

    bool init() {
        SDI_SET_VALUE(bool, "2pselected", false);
        if (!GJGarageLayer::init()) return false;
        if (!m_cursor1 || !m_cursor2 || !m_playerObject) return true;

        auto GM = GameManager::get();
        auto winSize = CCDirector::get()->getWinSize();

        auto cursor3 = CCSprite::createWithSpriteFrameName("GJ_select_001.png");
        auto cursor4 = CCSprite::createWithSpriteFrameName("GJ_select_001.png");
        if (!cursor3 || !cursor4) return true;
        m_fields->m_cursor3 = cursor3;
        m_fields->m_cursor4 = cursor4;

        m_fields->m_cursor3->setScale(0.85f);
        m_fields->m_cursor3->setID("cursor-3"_spr);
        m_fields->m_cursor3->setVisible(false);
        m_fields->m_cursor4->setScale(0.85f);
        m_fields->m_cursor4->setID("cursor-4"_spr);
        m_fields->m_cursor4->setVisible(false);

        m_cursor1->setZOrder(101);
        m_cursor2->setZOrder(101);
        this->addChild(m_fields->m_cursor3, 101);
        this->addChild(m_fields->m_cursor4, 101);

        auto c1Label = CCLabelBMFont::create("P1", "bigFont.fnt");
        c1Label->setScale(0.3f);
        c1Label->setAnchorPoint({0.f, 1.f});
        c1Label->setColor({255, 255, 0});
        c1Label->setID("c1-player-label"_spr);
        m_cursor1->addChild(c1Label);
        c1Label->setPosition({2.5f, m_cursor1->getContentHeight() - 1.f});

        auto c2Label = CCLabelBMFont::create("P1", "bigFont.fnt");
        c2Label->setScale(0.3f);
        c2Label->setAnchorPoint({0.f, 1.f});
        c2Label->setColor({255, 255, 0});
        c2Label->setID("c2-player-label"_spr);
        m_cursor2->addChild(c2Label);
        c2Label->setPosition({2.5f, m_cursor2->getContentHeight() - 1.f});

        auto c3Label = CCLabelBMFont::create("P2", "bigFont.fnt");
        c3Label->setScale(0.3f);
        c3Label->setAnchorPoint({1.f, 1.f});
        c3Label->setColor({0, 255, 255});
        c3Label->setID("c3-player-label"_spr);
        m_fields->m_cursor3->addChild(c3Label);
        c3Label->setPosition({m_fields->m_cursor3->getContentWidth() - 2.5f, m_fields->m_cursor3->getContentHeight() - 1.f});

        auto c4Label = CCLabelBMFont::create("P2", "bigFont.fnt");
        c4Label->setScale(0.3f);
        c4Label->setAnchorPoint({1.f, 1.f});
        c4Label->setColor({0, 255, 255});
        c4Label->setID("c4-player-label"_spr);
        m_fields->m_cursor4->addChild(c4Label);
        c4Label->setPosition({m_fields->m_cursor4->getContentWidth() - 2.5f, m_fields->m_cursor4->getContentHeight() - 1.f});

        m_playerObject->setPositionX(m_playerObject->getPositionX() - winSize.width/12);

        m_fields->player2 = SimplePlayer::create(0);
        m_fields->player2->setID("player2-icon"_spr);
        m_fields->player2->setScale(1.6f);
        m_fields->player2->setPosition(m_playerObject->getPosition());
        m_fields->player2->setPositionX(m_fields->player2->getPositionX() + winSize.width/6);

        m_fields->player2->setColor(GM->colorForIdx(sdi::kits::readEffective(sdi::KitSlot::P2, sdi::kits::primary)));
        int col2idx = sdi::kits::readEffective(sdi::KitSlot::P2, sdi::kits::secondary);
        int glowidx = sdi::kits::readEffective(sdi::KitSlot::P2, sdi::kits::glowColor);
        m_fields->player2->setSecondColor(GM->colorForIdx(col2idx));
        m_fields->player2->enableCustomGlowColor(GM->colorForIdx((glowidx == -1) ? col2idx : glowidx));
        m_fields->player2->m_hasGlowOutline = sdi::kits::readEffective(sdi::KitSlot::P2, sdi::kits::glow);
        m_fields->player2->updateColors();

        // first time initiation loooool
        // god i write such shit code
        if (SDI_GET_VALUE(int64_t, "lasttype", 0) < 90
        && SDI_GET_VALUE(int64_t, "lastmode", 0) == 0) {
            SDI_SET_VALUE(int64_t, "lasttype", 0);
        }

        switch (SDI_GET_VALUE(int64_t, "lastmode", 0)) {
            case 0:
                m_fields->player2->updatePlayerFrame(sdi::kits::read(sdi::KitSlot::P2, sdi::kits::cube), IconType::Cube);
                break;
            case 1:
                m_fields->player2->updatePlayerFrame(sdi::kits::read(sdi::KitSlot::P2, sdi::kits::ship), IconType::Ship);
                break;
            case 2:
                m_fields->player2->updatePlayerFrame(sdi::kits::read(sdi::KitSlot::P2, sdi::kits::ball), IconType::Ball);
                break;
            case 3:
                m_fields->player2->updatePlayerFrame(sdi::kits::read(sdi::KitSlot::P2, sdi::kits::ufo), IconType::Ufo);
                break;
            case 4:
                m_fields->player2->updatePlayerFrame(sdi::kits::read(sdi::KitSlot::P2, sdi::kits::wave), IconType::Wave);
                break;
            case 5:
                m_fields->player2->updatePlayerFrame(sdi::kits::read(sdi::KitSlot::P2, sdi::kits::robot), IconType::Robot);
                break;
            case 6:
                m_fields->player2->updatePlayerFrame(sdi::kits::read(sdi::KitSlot::P2, sdi::kits::spider), IconType::Spider);
                break;
            case 7:
                m_fields->player2->updatePlayerFrame(sdi::kits::read(sdi::KitSlot::P2, sdi::kits::swing), IconType::Swing);
                break;
            case 8:
                m_fields->player2->updatePlayerFrame(sdi::kits::read(sdi::KitSlot::P2, sdi::kits::jetpack), IconType::Jetpack);
                break;
        }

        m_fields->player2->updateColors();
        this->addChild(m_fields->player2);

        auto playerMenu = CCMenu::create();
        playerMenu->setContentSize(winSize);
        playerMenu->setPosition({0, 0});
        playerMenu->setID("player-buttons-menu"_spr);
        this->addChild(playerMenu);

        auto sprite1 = CCSprite::create("GJ_button_01.png");
        auto sprite2 = CCSprite::create("GJ_button_01.png");
        sprite1->setOpacity(0);
        sprite2->setOpacity(0);
        auto button1 = CCMenuItemSpriteExtra::create(sprite1, this, menu_selector(MyGarageLayer::on2PToggle));
        auto button2 = CCMenuItemSpriteExtra::create(sprite2, this, menu_selector(MyGarageLayer::on2PToggle));

        button1->setPosition(m_playerObject->getPosition());
        button2->setPosition(m_fields->player2->getPosition());
        button1->setContentSize({70.f, 50.f});
        button1->setID("player1-button"_spr);
        button2->setContentSize({70.f, 50.f});
        button2->setID("player2-button"_spr);

        playerMenu->addChild(button1);
        playerMenu->addChild(button2);

        auto addPlayerLabel = [this](SimplePlayer* preview, char const* caption, char const* id, ccColor3B color) {
            auto label = CCLabelBMFont::create(caption, "bigFont.fnt");
            if (!label) return label;
            label->setID(fmt::format("{}/{}", Mod::get()->getID(), id));
            label->setScale(0.35f);
            label->setColor(color);
            label->setPosition(preview->getPosition() + CCPoint{0.f, 34.f});
            addChild(label);
            return label;
        };
        m_fields->p1Label = addPlayerLabel(m_playerObject, "P1", "p1-preview-label", {255, 255, 0});
        m_fields->p2Label = addPlayerLabel(m_fields->player2, "P2", "p2-preview-label", {0, 255, 255});
        if (m_fields->p2Label) m_fields->p2Label->setOpacity(155);


        m_fields->arrow1 = CCSprite::createWithSpriteFrameName("navArrowBtn_001.png");
        m_fields->arrow2 = CCSprite::createWithSpriteFrameName("navArrowBtn_001.png");

        m_fields->arrow1->setScale(0.4f);
        m_fields->arrow1->setPosition({m_playerObject->getPositionX() - winSize.width/12, m_playerObject->getPositionY()});
        m_fields->arrow1->setID("arrow-1"_spr);

        m_fields->arrow2->setScale(0.4f);
        m_fields->arrow2->setFlipX(true);
        m_fields->arrow2->setPosition({m_fields->player2->getPositionX() + winSize.width/12, m_fields->player2->getPositionY()});
        m_fields->arrow2->setID("arrow-2"_spr);

        m_fields->arrow2->setVisible(false);

        auto actions1 = CCArray::create();
        actions1->addObject(CCMoveBy::create(0.5, {5, 0}));
        actions1->addObject(CCMoveBy::create(0.5, {-5, 0}));

        auto actions2 = CCArray::create();
        actions2->addObject(CCMoveBy::create(0.5, {-5, 0}));
        actions2->addObject(CCMoveBy::create(0.5, {5, 0}));

        m_fields->arrow1->runAction(CCRepeatForever::create(CCSequence::create(actions1)));
        m_fields->arrow2->runAction(CCRepeatForever::create(CCSequence::create(actions2)));

        this->addChild(m_fields->arrow1);
        this->addChild(m_fields->arrow2);


        auto swapSprite = CircleButtonSprite::createWithSprite("GJ_2PSwapBtn.png"_spr, 0.95, CircleBaseColor::Green, CircleBaseSize::Small);
        auto swapBtn = CCMenuItemSpriteExtra::create(swapSprite, this, menu_selector(MyGarageLayer::swap2PKit));
        swapBtn->setID("swap-2p-button"_spr);
        if (auto shardsMenu = this->getChildByID("shards-menu")) {
            shardsMenu->addChild(swapBtn);
            shardsMenu->updateLayout();
        }

        m_fields->appearanceListener = sdi::kits::AppearanceChanged{}.listen([this] {
            refreshKitPreview(true);
        });

        if (auto iconSave = sdi::compatibility::loadedIconSave()) {
            if (sdi::compatibility::supportsDualPresets(iconSave)) {
                m_fields->iconPresetListener = sdi::IconPresetApplied{}.listen([this] {
                    refreshKitPreview(false);
                    refreshKitPreview(true);
                });
            } else {
                static bool warnedAboutIconSave = false;
                if (!std::exchange(warnedAboutIconSave, true)) {
                    showKitNotification("Dual kit saving is unavailable with this version of Icon Save.",
                        NotificationIcon::Warning);
                }
            }
        }


        return true;
    }

    void setupPage(int p1, IconType p2) {
        GJGarageLayer::setupPage(p1, p2);
        if (!m_fields->m_cursor3 || !m_fields->m_cursor4) return;

        auto winSize = CCDirector::get()->getWinSize();
        auto menu = firstPageMenu(m_iconSelection);
        CCMenu* menu2 = nullptr;
        if (m_iconType == IconType::Special && m_iconSelection) {
            menu2 = firstPageMenu(m_iconSelection->getChildByType<ListButtonBar>(0));
        }

        int tag = 0;
        int tag2 = 0;

        switch (m_iconType) {
            case IconType::Cube:
                tag = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::cube);
                break;
            case IconType::Ship:
                tag = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::ship);
                break;
            case IconType::Ball:
                tag = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::ball);
                break;
            case IconType::Ufo:
                tag = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::ufo);
                break;
            case IconType::Wave:
                tag = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::wave);
                break;
            case IconType::Robot:
                tag = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::robot);
                break;
            case IconType::Spider:
                tag = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::spider);
                break;
            case IconType::Swing:
                tag = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::swing);
                break;
            case IconType::Jetpack:
                tag = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::jetpack);
                break;
            case IconType::Special:
                tag = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::trail);
                tag2 = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::shipFire);
                break;
            case IconType::DeathEffect:
                tag = sdi::kits::read(sdi::KitSlot::P2, sdi::kits::deathEffect);
                updateExplodeToggle(sdi::kits::read(sdi::KitSlot::P2, sdi::kits::explode));
                break;
            default:
                break;
        }

        if (menu) {
            if (auto child = menu->getChildByTag(tag)) {
                m_fields->m_cursor3->setVisible(true);
                m_fields->m_cursor3->setPosition({child->getPositionX() + winSize.width/2, child->getPositionY() + winSize.height/2});
            } else {
                m_fields->m_cursor3->setVisible(false);
            }
        } else {
            m_fields->m_cursor3->setVisible(false);
        }
        if (menu2) {
            if (auto child = menu2->getChildByTag(tag2)) {
                m_fields->m_cursor4->setVisible(true);
                m_fields->m_cursor4->setPosition({child->getPositionX() + winSize.width/2, child->getPositionY() + winSize.height/2});
            } else {
                m_fields->m_cursor4->setVisible(false);
            }
        } else {
            m_fields->m_cursor4->setVisible(false);
        }
    }

    void onSelect(CCObject* sender) {
        if (!m_fields->player2 || !m_fields->m_cursor3 || !m_fields->m_cursor4) {
            return GJGarageLayer::onSelect(sender);
        }
        auto GM = GameManager::get();

        int n = sender->getTag();
        bool isUnlocked = GM->isIconUnlocked(n, m_iconType);
        if (m_iconType == IconType::Special)
            isUnlocked = true;

        // same death effect cuz not working rn :(
        if (
            SDI_GET_VALUE(bool, "2pselected", false)
            && isUnlocked
            // && m_fields->type != IconType::DeathEffect
        ) {
            auto winSize = CCDirector::get()->getWinSize();
            bool isShipTrail = false;


            if (static_cast<int>(m_iconType) < 10) {
                m_fields->player2->updatePlayerFrame(n, m_iconType);
                m_fields->player2->updateColors();
            }

            switch (m_iconType) {
                case IconType::Cube:
                    if (SDI_GET_VALUE(int64_t, "lasttype", 0) != 0 || sdi::kits::read(sdi::KitSlot::P2, sdi::kits::cube) != n) {
                        sdi::kits::write(sdi::KitSlot::P2, sdi::kits::cube, n);
                        SDI_SET_VALUE(int64_t, "lasttype", 0);
                        SDI_SET_VALUE(int64_t, "lastmode", 0);
                        m_fields->player2->setScale(1.6f);
                    } else {
                        GJGarageLayer::showUnlockPopup(n, UnlockType::Cube);
                        return;
                    }
                    break;
                case IconType::Ship:
                    if (SDI_GET_VALUE(int64_t, "lasttype", 0) != 1 || sdi::kits::read(sdi::KitSlot::P2, sdi::kits::ship) != n) {
                        sdi::kits::write(sdi::KitSlot::P2, sdi::kits::ship, n);
                        SDI_SET_VALUE(int64_t, "lasttype", 1);
                        SDI_SET_VALUE(int64_t, "lastmode", 1);
                        m_fields->player2->setScale(1.6f);
                    } else {
                        GJGarageLayer::showUnlockPopup(n, UnlockType::Ship);
                        return;
                    }
                    break;
                case IconType::Ball:
                    if (SDI_GET_VALUE(int64_t, "lasttype", 0) != 2 || sdi::kits::read(sdi::KitSlot::P2, sdi::kits::ball) != n) {
                        sdi::kits::write(sdi::KitSlot::P2, sdi::kits::ball, n);
                        SDI_SET_VALUE(int64_t, "lasttype", 2);
                        SDI_SET_VALUE(int64_t, "lastmode", 2);
                        m_fields->player2->setScale(1.6f);
                    } else {
                        GJGarageLayer::showUnlockPopup(n, UnlockType::Ball);
                        return;
                    }
                    break;
                case IconType::Ufo:
                    if (SDI_GET_VALUE(int64_t, "lasttype", 0) != 3 || sdi::kits::read(sdi::KitSlot::P2, sdi::kits::ufo) != n) {
                        sdi::kits::write(sdi::KitSlot::P2, sdi::kits::ufo, n);
                        SDI_SET_VALUE(int64_t, "lasttype", 3);
                        SDI_SET_VALUE(int64_t, "lastmode", 3);
                        m_fields->player2->setScale(1.6f);
                    } else {
                        GJGarageLayer::showUnlockPopup(n, UnlockType::Bird);
                        return;
                    }
                    break;
                case IconType::Wave:
                    if (SDI_GET_VALUE(int64_t, "lasttype", 0) != 4 || sdi::kits::read(sdi::KitSlot::P2, sdi::kits::wave) != n) {
                        sdi::kits::write(sdi::KitSlot::P2, sdi::kits::wave, n);
                        SDI_SET_VALUE(int64_t, "lasttype", 4);
                        SDI_SET_VALUE(int64_t, "lastmode", 4);
                        m_fields->player2->setScale(1.6f);
                    } else {
                        GJGarageLayer::showUnlockPopup(n, UnlockType::Dart);
                        return;
                    }
                    break;
                case IconType::Robot:
                    if (SDI_GET_VALUE(int64_t, "lasttype", 0) != 5 || sdi::kits::read(sdi::KitSlot::P2, sdi::kits::robot) != n) {
                        sdi::kits::write(sdi::KitSlot::P2, sdi::kits::robot, n);
                        SDI_SET_VALUE(int64_t, "lasttype", 5);
                        SDI_SET_VALUE(int64_t, "lastmode", 5);
                        m_fields->player2->setScale(1.6f);
                    } else {
                        GJGarageLayer::showUnlockPopup(n, UnlockType::Robot);
                        return;
                    }
                    break;
                case IconType::Spider:
                    if (SDI_GET_VALUE(int64_t, "lasttype", 0) != 6 || sdi::kits::read(sdi::KitSlot::P2, sdi::kits::spider) != n) {
                        sdi::kits::write(sdi::KitSlot::P2, sdi::kits::spider, n);
                        SDI_SET_VALUE(int64_t, "lasttype", 6);
                        SDI_SET_VALUE(int64_t, "lastmode", 6);
                        m_fields->player2->setScale(1.6f);
                    } else {
                        GJGarageLayer::showUnlockPopup(n, UnlockType::Spider);
                        return;
                    }
                    break;
                case IconType::Swing:
                    if (SDI_GET_VALUE(int64_t, "lasttype", 0) != 7 || sdi::kits::read(sdi::KitSlot::P2, sdi::kits::swing) != n) {
                        sdi::kits::write(sdi::KitSlot::P2, sdi::kits::swing, n);
                        SDI_SET_VALUE(int64_t, "lasttype", 7);
                        SDI_SET_VALUE(int64_t, "lastmode", 7);
                        m_fields->player2->setScale(1.6f);
                    } else {
                        GJGarageLayer::showUnlockPopup(n, UnlockType::Swing);
                        return;
                    }
                    break;
                case IconType::Jetpack:
                    if (SDI_GET_VALUE(int64_t, "lasttype", 0) != 8 || sdi::kits::read(sdi::KitSlot::P2, sdi::kits::jetpack) != n) {
                        sdi::kits::write(sdi::KitSlot::P2, sdi::kits::jetpack, n);
                        SDI_SET_VALUE(int64_t, "lasttype", 8);
                        SDI_SET_VALUE(int64_t, "lastmode", 8);
                        m_fields->player2->setScale(1.5f);
                    } else {
                        GJGarageLayer::showUnlockPopup(n, UnlockType::Jetpack);
                        return;
                    }
                    break;
                case IconType::Special:
                    if (static_cast<CCMenuItemSpriteExtra*>(sender)->m_iconType == IconType::Special) {
                        if (GM->isIconUnlocked(n, IconType::Special) && (SDI_GET_VALUE(int64_t, "lasttype", 0) != 99 || sdi::kits::read(sdi::KitSlot::P2, sdi::kits::trail) != n)) {
                            sdi::kits::write(sdi::KitSlot::P2, sdi::kits::trail, n);
                            SDI_SET_VALUE(int64_t, "lasttype", 99);
                        } else {
                            GJGarageLayer::showUnlockPopup(n, UnlockType::Streak);
                            return;
                        }
                    } else if (static_cast<CCMenuItemSpriteExtra*>(sender)->m_iconType == IconType::ShipFire) {
                        if (GM->isIconUnlocked(n, IconType::ShipFire) && (SDI_GET_VALUE(int64_t, "lasttype", 0) != 101 || sdi::kits::read(sdi::KitSlot::P2, sdi::kits::shipFire) != n)) {
                            sdi::kits::write(sdi::KitSlot::P2, sdi::kits::shipFire, n);
                            SDI_SET_VALUE(int64_t, "lasttype", 101);
                            isShipTrail = true;
                        } else {
                            GJGarageLayer::showUnlockPopup(n, UnlockType::ShipFire);
                            return;
                        }
                    }
                    break;
                case IconType::DeathEffect:
                    if (SDI_GET_VALUE(int64_t, "lasttype", 0) != 98 || sdi::kits::read(sdi::KitSlot::P2, sdi::kits::deathEffect) != n) {
                        sdi::kits::write(sdi::KitSlot::P2, sdi::kits::deathEffect, n);
                        SDI_SET_VALUE(int64_t, "lasttype", 98);
                    } else {
                        GJGarageLayer::showUnlockPopup(n, UnlockType::Death);
                        return;
                    }
                    break;
                default:
                    log::warn("Garage onSelect: unsupported P2 icon type {} for item {}", static_cast<int>(m_iconType), n);
                    break;
            }

            if (static_cast<int>(m_iconType) < 10) {
                m_fields->player2->updatePlayerFrame(n, m_iconType);
                m_fields->player2->updateColors();
            }

            auto cursor = isShipTrail ? m_fields->m_cursor4 : m_fields->m_cursor3;

            cursor->setPosition({static_cast<CCNode*>(sender)->getPositionX() + winSize.width/2, static_cast<CCNode*>(sender)->getPositionY() + winSize.height/2});
            cursor->setVisible(true);

        } else {
            GJGarageLayer::onSelect(sender);
        }
    }

    void updatePlayerColors() {
        GJGarageLayer::updatePlayerColors();

        if (m_fields->player2) {
            auto GM = GameManager::get();
            m_fields->player2->setColor(GM->colorForIdx(sdi::kits::readEffective(sdi::KitSlot::P2, sdi::kits::primary)));
            int col2idx = sdi::kits::readEffective(sdi::KitSlot::P2, sdi::kits::secondary);
            int glowidx = sdi::kits::readEffective(sdi::KitSlot::P2, sdi::kits::glowColor);
            m_fields->player2->setSecondColor(GM->colorForIdx(col2idx));
            m_fields->player2->enableCustomGlowColor(GM->colorForIdx((glowidx == -1) ? col2idx : glowidx));
            m_fields->player2->m_hasGlowOutline = sdi::kits::readEffective(sdi::KitSlot::P2, sdi::kits::glow);
            m_fields->player2->updateColors();
        }
    }
};
