#include "Macros.hpp"
#include "../compatibility/Appearance.hpp"
#include "../compatibility/IconSave.hpp"
#include "../compatibility/CompatibilityManager.hpp"
#include "../core/KitStorage.hpp"
#include "../ui/DualIconTools.hpp"
#include "../ui/Notifications.hpp"
#include <Geode/Geode.hpp>
#include <Geode/loader/Dispatch.hpp>
#include <Geode/modify/GJGarageLayer.hpp>

using namespace geode::prelude;

class $modify(MyGarageLayer, GJGarageLayer) {
    struct Fields {
        CCSprite *arrow1 = nullptr;
        CCSprite *arrow2 = nullptr;
        SimplePlayer *player2 = nullptr;

        CCSprite *m_cursor3 = nullptr;
        CCSprite *m_cursor4 = nullptr;
        int iconPage = -1;
        int shipFirePage = -1;
        bool pageMoving = false;
        bool customPageVisible = false;
        geode::comm::ListenerHandle kitOperationListener;
        geode::comm::ListenerHandle appearanceListener;
        sdi::kits::KitHistory kitHistory;
        CCLabelBMFont *p1Label = nullptr;
        CCLabelBMFont *p2Label = nullptr;
        CCMenuItemSpriteExtra *linkButton = nullptr;
    };

    static void onModify(auto &self) {
        (void)self.setHookPriorityAfterPost("GJGarageLayer::init", "geode.node-ids");
        (void)self.setHookPriority("GJGarageLayer::onSelect", Priority::Replace);
        (void)self.setHookPriority("GJGarageLayer::onSpecial", Priority::Replace);
    }

    int visiblePage(ListButtonBar *bar) {
        return bar && bar->m_scrollLayer ? bar->getPage() : -1;
    }

    ListButtonBar *shipFireBar() {
        return m_iconType == IconType::Special && m_iconSelection ? m_iconSelection->getChildByType<ListButtonBar>(0)
                                                                  : nullptr;
    }

    CCMenu *visiblePageMenu(ListButtonBar *bar, int index) {
        if (index < 0 || !bar || !bar->m_pages || static_cast<unsigned>(index) >= bar->m_pages->count())
            return nullptr;
        auto page = typeinfo_cast<CCNode *>(bar->m_pages->objectAtIndex(index));
        return page && page->isVisible() ? page->getChildByType<CCMenu>(0) : nullptr;
    }

    sdi::KitSlot activeKit() {
        return SDI_GET_VALUE(bool, "2pselected", false) ? sdi::KitSlot::P2 : sdi::KitSlot::P1;
    }

    void updateExplodeToggle() {
        if (m_iconType != IconType::DeathEffect)
            return;
        auto menu = m_iconSelection ? m_iconSelection->getChildByType<CCMenu>(0) : nullptr;
        if (auto toggler = menu ? menu->getChildByType<CCMenuItemToggler>(0) : nullptr) {
            toggler->setEnabled(activeKit() != sdi::KitSlot::P2 || !sdi::kits::isLinked(sdi::kits::Link::Effects));
            toggler->toggle(!sdi::kits::readEffective(activeKit(), sdi::kits::explode));
        }
    }

    void placeCursor(CCSprite *cursor, CCMenu *menu, int tag) {
        if (!cursor || !cursor->getParent())
            return;
        auto item = menu && menu->isVisible() && tag > 0 ? menu->getChildByTag(tag) : nullptr;
        cursor->setVisible(item && item->isVisible());
        if (cursor->isVisible()) {
            auto position = item->convertToWorldSpaceAR({0.f, 0.f});
            cursor->setPosition(cursor->getParent()->convertToNodeSpace(position));
        }
    }

    bool isCustomPageVisible() {
        auto page = getChildByID("hiimjustin000.more_icons/icon-selection-bar");
        return page && page->isVisible();
    }

    void updateKitCursors() {
        if (!m_fields->m_cursor3 || !m_fields->m_cursor4)
            return;
        bool special = m_iconType == IconType::Special;
        auto fireBar = shipFireBar();
        m_fields->iconPage = visiblePage(m_iconSelection);
        m_fields->shipFirePage = visiblePage(fireBar);
        m_fields->customPageVisible = isCustomPageVisible();
        if (m_fields->customPageVisible) {
            m_fields->m_cursor3->setVisible(false);
            m_fields->m_cursor4->setVisible(false);
            return;
        }
        auto menu = visiblePageMenu(m_iconSelection, m_fields->iconPage);
        auto fireMenu = visiblePageMenu(fireBar, m_fields->shipFirePage);
        auto frame = sdi::kits::frame(m_iconType);
        auto update = [&](sdi::KitSlot slot, CCSprite *cursor, CCSprite *fireCursor) {
            int tag = 0;
            if (frame)
                tag = sdi::kits::loadEffective(slot).*frame;
            else if (special)
                tag = sdi::kits::readEffective(slot, sdi::kits::trail);
            else if (m_iconType == IconType::DeathEffect)
                tag = sdi::kits::readEffective(slot, sdi::kits::deathEffect);
            placeCursor(cursor, menu, tag);
            placeCursor(fireCursor, fireMenu, special ? sdi::kits::readEffective(slot, sdi::kits::shipFire) : 0);
        };
        update(sdi::KitSlot::P1, m_cursor1, m_cursor2);
        update(sdi::KitSlot::P2, m_fields->m_cursor3, m_fields->m_cursor4);
    }

    void followPageScroll(float) {
        auto fireBar = shipFireBar();
        auto isMoving = [](ListButtonBar *bar) {
            return bar && bar->m_scrollLayer && bar->m_scrollLayer->m_pageMoving;
        };
        bool moving = isMoving(m_iconSelection) || isMoving(fireBar);
        if (moving || m_fields->pageMoving || visiblePage(m_iconSelection) != m_fields->iconPage ||
            visiblePage(fireBar) != m_fields->shipFirePage || isCustomPageVisible() != m_fields->customPageVisible) {
            updateKitCursors();
        }
        m_fields->pageMoving = moving;
    }

    void selectActiveKit(bool secondPlayer) {
        sdi::appearance::selectGaragePlayer(secondPlayer);
        updateKitCursors();
        updateExplodeToggle();
        if (auto arrow = m_fields->arrow1)
            arrow->setVisible(!secondPlayer);
        if (auto arrow = m_fields->arrow2)
            arrow->setVisible(secondPlayer);
        if (auto label = m_fields->p1Label)
            label->setOpacity(secondPlayer ? 155 : 255);
        if (auto label = m_fields->p2Label)
            label->setOpacity(secondPlayer ? 255 : 155);
        updateLinkButton();
    }

    void on2PToggle(CCObject *sender) {
        bool secondPlayer = static_cast<CCNode *>(sender)->getID() == "player2-button"_spr;
        selectActiveKit(secondPlayer);
        if (secondPlayer)
            sdi::ui::offerInitialCopy();
    }

    void selectKitPreview(sdi::KitSlot slot, IconType mode) {
        selectActiveKit(slot == sdi::KitSlot::P2);
        auto frame = sdi::kits::frame(mode);
        if (!frame)
            return;
        if (m_iconType != mode)
            GJGarageLayer::selectTab(mode);

        // Follow the displayed icon to its own page without selecting a new frame in the kit.
        auto bar = m_iconSelection;
        int tag = sdi::kits::loadEffective(slot).*frame;
        if (m_iconType == mode && bar && bar->m_pages && !isCustomPageVisible()) {
            for (unsigned i = 0; i < bar->m_pages->count(); ++i) {
                auto page = typeinfo_cast<CCNode *>(bar->m_pages->objectAtIndex(i));
                auto menu = page ? page->getChildByType<CCMenu>(0) : nullptr;
                if (!menu || !menu->getChildByTag(tag))
                    continue;
                if (visiblePage(bar) != static_cast<int>(i))
                    bar->goToPage(static_cast<int>(i));
                break;
            }
        }
        updateKitCursors();
        updateLinkButton();
        Dispatch<GJGarageLayer *>("nylunull.different_dual_icon/garage-appearance-v1").send(this);
    }

    IconType previewMode(bool secondPlayer) const {
        return secondPlayer ? static_cast<IconType>(SDI_GET_VALUE(int64_t, "lastmode", 0))
                            : GameManager::get()->m_playerIconType;
    }

    void refreshKitColors(bool secondPlayer) {
        auto gm = GameManager::get();
        auto preview = secondPlayer ? m_fields->player2 : m_playerObject;
        if (!preview)
            return;
        auto slot = secondPlayer ? sdi::KitSlot::P2 : sdi::KitSlot::P1;
        auto palette = sdi::kits::resolvePalette(slot, previewMode(secondPlayer));
        preview->setColor(gm->colorForIdx(palette.primary));
        preview->setSecondColor(gm->colorForIdx(palette.secondary));
        preview->enableCustomGlowColor(gm->colorForIdx(palette.glowColor));
        preview->m_hasGlowOutline = palette.glow;
        preview->updateColors();
    }

    void refreshKitPreview(bool secondPlayer) {
        auto slot = secondPlayer ? sdi::KitSlot::P2 : sdi::KitSlot::P1;
        auto preview = secondPlayer ? m_fields->player2 : m_playerObject;
        if (!preview)
            return;
        auto mode = previewMode(secondPlayer);
        if (auto member = sdi::kits::frame(mode)) {
            auto kit = sdi::kits::loadEffective(slot);
            preview->updatePlayerFrame(kit.*member, mode);
        }
        refreshKitColors(secondPlayer);
    }

    void openDualTools(CCObject *) {
        auto mode = static_cast<IconType>(SDI_GET_VALUE(int64_t, "lastmode", 0));
        sdi::ui::openDualIconTools(this, m_fields->kitHistory, mode,
                                   [this](auto slot, auto type) { selectKitPreview(slot, type); });
    }

    std::optional<sdi::kits::Link> selectedLink() {
        if (sdi::kits::frame(m_iconType))
            return sdi::kits::Link::Icons;
        if (m_iconType == IconType::Special || m_iconType == IconType::DeathEffect)
            return sdi::kits::Link::Effects;
        return std::nullopt;
    }

    void updateLinkButton() {
        if (!m_fields->linkButton)
            return;
        auto link = selectedLink();
        m_fields->linkButton->setVisible(activeKit() == sdi::KitSlot::P2 && link && sdi::kits::isLinked(*link));
    }

    void unlinkSelection(CCObject *) {
        if (auto link = selectedLink())
            sdi::kits::setLink(*link, false);
    }

    void onSpecial(CCObject *sender) {
        if (activeKit() == sdi::KitSlot::P2) {
            if (sdi::kits::isLinked(sdi::kits::Link::Effects))
                return;
            sdi::kits::write(sdi::KitSlot::P2, sdi::kits::explode, static_cast<CCMenuItemToggler *>(sender)->isOn());
        } else {
            GJGarageLayer::onSpecial(sender);
        }
        sdi::appearance::queueUpdate();
    }

    bool init() {
        sdi::appearance::selectGaragePlayer(false);
        if (!GJGarageLayer::init())
            return false;
        if (!m_cursor1 || !m_cursor2 || !m_playerObject)
            return true;

        auto winSize = CCDirector::get()->getWinSize();

        auto cursor3 = CCSprite::createWithSpriteFrameName("GJ_select_001.png");
        auto cursor4 = CCSprite::createWithSpriteFrameName("GJ_select_001.png");
        if (!cursor3 || !cursor4)
            return true;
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
        c3Label->setPosition(
            {m_fields->m_cursor3->getContentWidth() - 2.5f, m_fields->m_cursor3->getContentHeight() - 1.f});

        auto c4Label = CCLabelBMFont::create("P2", "bigFont.fnt");
        c4Label->setScale(0.3f);
        c4Label->setAnchorPoint({1.f, 1.f});
        c4Label->setColor({0, 255, 255});
        c4Label->setID("c4-player-label"_spr);
        m_fields->m_cursor4->addChild(c4Label);
        c4Label->setPosition(
            {m_fields->m_cursor4->getContentWidth() - 2.5f, m_fields->m_cursor4->getContentHeight() - 1.f});

        m_playerObject->setPositionX(m_playerObject->getPositionX() - winSize.width / 12);

        m_fields->player2 = SimplePlayer::create(0);
        m_fields->player2->setID("player2-icon"_spr);
        m_fields->player2->setScale(1.6f);
        m_fields->player2->setPosition(m_playerObject->getPosition());
        m_fields->player2->setPositionX(m_fields->player2->getPositionX() + winSize.width / 6);

        if (SDI_GET_VALUE(int64_t, "lasttype", 0) < 90 && SDI_GET_VALUE(int64_t, "lastmode", 0) == 0) {
            SDI_SET_VALUE(int64_t, "lasttype", 0);
        }
        refreshKitPreview(true);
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

        auto addPlayerLabel = [this](SimplePlayer *preview, char const *caption, char const *id, ccColor3B color) {
            auto label = CCLabelBMFont::create(caption, "bigFont.fnt");
            if (!label)
                return label;
            label->setID(fmt::format("{}/{}", Mod::get()->getID(), id));
            label->setScale(0.35f);
            label->setColor(color);
            label->setPosition(preview->getPosition() + CCPoint{0.f, 34.f});
            addChild(label);
            return label;
        };
        m_fields->p1Label = addPlayerLabel(m_playerObject, "P1", "p1-preview-label", {255, 255, 0});
        m_fields->p2Label = addPlayerLabel(m_fields->player2, "P2", "p2-preview-label", {0, 255, 255});
        if (m_fields->p2Label)
            m_fields->p2Label->setOpacity(155);

        if (auto link = sdi::ui::linkSprite(15.f)) {
            auto button = CCMenuItemSpriteExtra::create(link, this, menu_selector(MyGarageLayer::unlinkSelection));
            button->setID("unlink-current-category"_spr);
            button->setPosition(m_fields->player2->getPosition() + CCPoint{20.f, 34.f});
            playerMenu->addChild(button);
            m_fields->linkButton = button;
            updateLinkButton();
        }

        m_fields->arrow1 = CCSprite::createWithSpriteFrameName("navArrowBtn_001.png");
        m_fields->arrow2 = CCSprite::createWithSpriteFrameName("navArrowBtn_001.png");

        m_fields->arrow1->setScale(0.4f);
        m_fields->arrow1->setPosition(
            {m_playerObject->getPositionX() - winSize.width / 12, m_playerObject->getPositionY()});
        m_fields->arrow1->setID("arrow-1"_spr);

        m_fields->arrow2->setScale(0.4f);
        m_fields->arrow2->setFlipX(true);
        m_fields->arrow2->setPosition(
            {m_fields->player2->getPositionX() + winSize.width / 12, m_fields->player2->getPositionY()});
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

        if (auto shardsMenu = this->getChildByID("shards-menu")) {
            if (auto sprite = CircleButtonSprite::createWithSprite("GJ_DualTools.png"_spr, 0.86f, CircleBaseColor::Cyan,
                                                                   CircleBaseSize::Small)) {
                auto tools = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(MyGarageLayer::openDualTools));
                tools->setID("dual-icon-tools-button"_spr);
                shardsMenu->addChild(tools);
            }
            shardsMenu->updateLayout();
        }

        m_fields->kitOperationListener =
            sdi::kits::KitOperation{}.listen([this](sdi::kits::KitPair const &before, bool undoing) {
                if (!isRunning())
                    return;
                if (!undoing)
                    m_fields->kitHistory.push_back(before);
                if (before.p1 != sdi::kits::load(sdi::KitSlot::P1))
                    refreshKitPreview(false);
            });
        m_fields->appearanceListener = sdi::kits::AppearanceChanged{}.listen([this] {
            if (!isRunning())
                return;
            if (sdi::kits::modeColorsEnabled())
                refreshKitColors(false);
            else
                GJGarageLayer::updatePlayerColors();
            refreshKitPreview(true);
            updateKitCursors();
            updateExplodeToggle();
            updateLinkButton();
            Dispatch<GJGarageLayer *>("nylunull.different_dual_icon/garage-appearance-v1").send(this);
        });

        if (auto iconSave = sdi::compatibility::loadedIconSave()) {
            if (!sdi::compatibility::supportsDualPresets(iconSave)) {
                static bool warnedAboutIconSave = false;
                if (!std::exchange(warnedAboutIconSave, true)) {
                    showKitNotification("Dual kit saving is unavailable with this version of Icon Save.",
                                        NotificationIcon::Warning);
                }
            }
        }

        updateKitCursors();
        updateExplodeToggle();
        schedule(schedule_selector(MyGarageLayer::followPageScroll));
        return true;
    }

    void setupPage(int page, IconType type) {
        GJGarageLayer::setupPage(page, type);
        updateKitCursors();
        updateExplodeToggle();
        updateLinkButton();
    }

    void onSelect(CCObject *sender) {
        sdi::appearance::queueUpdate();
        if (!m_fields->player2 || !m_fields->m_cursor3 || !m_fields->m_cursor4) {
            return GJGarageLayer::onSelect(sender);
        }
        auto GM = GameManager::get();

        int n = sender->getTag();
        bool isUnlocked = GM->isIconUnlocked(n, m_iconType);
        if (m_iconType == IconType::Special)
            isUnlocked = true;

        if (activeKit() == sdi::KitSlot::P2 && isUnlocked) {
            if (auto link = selectedLink(); link && sdi::kits::isLinked(*link)) {
                sdi::ui::showLinkedHint();
                return;
            }
            switch (m_iconType) {
            case IconType::Cube:
                if (SDI_GET_VALUE(int64_t, "lasttype", 0) != 0 ||
                    sdi::kits::read(sdi::KitSlot::P2, sdi::kits::cube) != n) {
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
                if (SDI_GET_VALUE(int64_t, "lasttype", 0) != 1 ||
                    sdi::kits::read(sdi::KitSlot::P2, sdi::kits::ship) != n) {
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
                if (SDI_GET_VALUE(int64_t, "lasttype", 0) != 2 ||
                    sdi::kits::read(sdi::KitSlot::P2, sdi::kits::ball) != n) {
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
                if (SDI_GET_VALUE(int64_t, "lasttype", 0) != 3 ||
                    sdi::kits::read(sdi::KitSlot::P2, sdi::kits::ufo) != n) {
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
                if (SDI_GET_VALUE(int64_t, "lasttype", 0) != 4 ||
                    sdi::kits::read(sdi::KitSlot::P2, sdi::kits::wave) != n) {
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
                if (SDI_GET_VALUE(int64_t, "lasttype", 0) != 5 ||
                    sdi::kits::read(sdi::KitSlot::P2, sdi::kits::robot) != n) {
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
                if (SDI_GET_VALUE(int64_t, "lasttype", 0) != 6 ||
                    sdi::kits::read(sdi::KitSlot::P2, sdi::kits::spider) != n) {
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
                if (SDI_GET_VALUE(int64_t, "lasttype", 0) != 7 ||
                    sdi::kits::read(sdi::KitSlot::P2, sdi::kits::swing) != n) {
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
                if (SDI_GET_VALUE(int64_t, "lasttype", 0) != 8 ||
                    sdi::kits::read(sdi::KitSlot::P2, sdi::kits::jetpack) != n) {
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
                if (static_cast<CCMenuItemSpriteExtra *>(sender)->m_iconType == IconType::Special) {
                    if (GM->isIconUnlocked(n, IconType::Special) &&
                        (SDI_GET_VALUE(int64_t, "lasttype", 0) != 99 ||
                         sdi::kits::read(sdi::KitSlot::P2, sdi::kits::trail) != n)) {
                        sdi::kits::write(sdi::KitSlot::P2, sdi::kits::trail, n);
                        SDI_SET_VALUE(int64_t, "lasttype", 99);
                    } else {
                        GJGarageLayer::showUnlockPopup(n, UnlockType::Streak);
                        return;
                    }
                } else if (static_cast<CCMenuItemSpriteExtra *>(sender)->m_iconType == IconType::ShipFire) {
                    if (GM->isIconUnlocked(n, IconType::ShipFire) &&
                        (SDI_GET_VALUE(int64_t, "lasttype", 0) != 101 ||
                         sdi::kits::read(sdi::KitSlot::P2, sdi::kits::shipFire) != n)) {
                        sdi::kits::write(sdi::KitSlot::P2, sdi::kits::shipFire, n);
                        SDI_SET_VALUE(int64_t, "lasttype", 101);
                    } else {
                        GJGarageLayer::showUnlockPopup(n, UnlockType::ShipFire);
                        return;
                    }
                }
                break;
            case IconType::DeathEffect:
                if (SDI_GET_VALUE(int64_t, "lasttype", 0) != 98 ||
                    sdi::kits::read(sdi::KitSlot::P2, sdi::kits::deathEffect) != n) {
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

            if (sdi::kits::frame(m_iconType)) {
                m_fields->player2->updatePlayerFrame(n, m_iconType);
                refreshKitColors(true);
            }

        } else {
            GJGarageLayer::onSelect(sender);
            if (sdi::kits::modeColorsEnabled())
                refreshKitColors(false);
            if (sdi::kits::isLinked(sdi::kits::Link::Icons))
                refreshKitPreview(true);
        }
        updateKitCursors();
    }

    void updatePlayerColors() {
        GJGarageLayer::updatePlayerColors();

        if (sdi::kits::modeColorsEnabled())
            refreshKitColors(false);
        refreshKitColors(true);
    }
};
