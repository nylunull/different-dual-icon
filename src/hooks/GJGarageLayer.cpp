#include "../compatibility/Appearance.hpp"
#include "../compatibility/MoreIcons.hpp"
#include "../compatibility/IconSave.hpp"
#include "../compatibility/CompatibilityManager.hpp"
#include "../core/KitStorage.hpp"
#include "../ui/DualIconTools.hpp"
#include "../ui/components/IconPreview.hpp"
#include "../ui/garage/GarageSelection.hpp"
#include "../ui/garage/GarageControls.hpp"
#include "../ui/garage/GaragePreviewPalette.hpp"
#include "../ui/Notifications.hpp"
#include <Geode/Geode.hpp>
#include <Geode/loader/Dispatch.hpp>
#include <Geode/modify/GJGarageLayer.hpp>
#include <Geode/ui/Style.hpp>

using namespace geode::prelude;

class $modify(MyGarageLayer, GJGarageLayer) {
    struct Fields {
        CCSprite *arrow1 = nullptr;
        CCSprite *arrow2 = nullptr;
        SimplePlayer *player2 = nullptr;
        WeakRef<ListButtonBar> customBar;
        CCNode *nativeCursorHolder = nullptr;
        CCSprite *p1Cursor = nullptr;
        CCSprite *p1FireCursor = nullptr;

        CCSprite *m_cursor3 = nullptr;
        CCSprite *m_cursor4 = nullptr;

        int iconPage = -1;
        int shipFirePage = -1;
        int customPage = -1;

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
        (void)self.setHookPriorityBeforePre("GJGarageLayer::onSelect", "hiimjustin000.more_icons");
        (void)self.setHookPriorityAfterPost("GJGarageLayer::setupPage", "hiimjustin000.more_icons");
        (void)self.setHookPriority("GJGarageLayer::onSpecial", Priority::Replace);
    }

    int visiblePage(ListButtonBar *bar) {
        return bar && bar -> m_scrollLayer ? bar -> getPage() : -1;
    }

    ListButtonBar *shipFireBar() {
        return m_iconType == IconType::Special && m_iconSelection ? m_iconSelection -> getChildByType<ListButtonBar>(0) : nullptr;
    }

    CCMenu *visiblePageMenu(ListButtonBar *bar, int index) {
        if (index < 0 || !bar || !bar -> m_pages || static_cast<unsigned>(index) >= bar -> m_pages -> count()) {
            return nullptr;
        }

        auto page = typeinfo_cast<CCNode *>(bar -> m_pages -> objectAtIndex(index));

        return page && page -> isVisible() ? page -> getChildByType<CCMenu>(0) : nullptr;
    }

    sdi::KitSlot activeKit() {
        return Mod::get() -> getSavedValue<bool>("2pselected", false) ? sdi::KitSlot::P2 : sdi::KitSlot::P1;
    }

    void updateExplodeToggle() {
        if (m_iconType != IconType::DeathEffect) {
            return;
        }

        auto menu = m_iconSelection ? m_iconSelection -> getChildByType<CCMenu>(0) : nullptr;

        if (auto toggler = menu ? menu -> getChildByType<CCMenuItemToggler>(0) : nullptr) {
            toggler -> setEnabled(activeKit() != sdi::KitSlot::P2 || !sdi::kits::isLinked(sdi::kits::Link::Effects));
            toggler -> toggle(!sdi::kits::readEffective(activeKit(), sdi::kits::explode));
        }
    }

    void placeCursor(CCSprite *cursor, CCNode *item) {
        if (!cursor || !cursor -> getParent()) {
            return;
        }

        cursor -> setVisible(item && item -> isVisible());

        if (cursor -> isVisible()) {
            auto position = item -> convertToWorldSpaceAR({0.f, 0.f});
            cursor -> setPosition(cursor -> getParent() -> convertToNodeSpace(position));
        }
    }

    void placeCursor(CCSprite *cursor, CCMenu *menu, int tag) {
        placeCursor(cursor, menu && menu -> isVisible() && tag > 0 ? menu -> getChildByTag(tag) : nullptr);
    }

    CCNode *customItem(CCMenu *menu, IconType type, std::string const &name) {
        if (!menu || !menu -> isVisible() || name.empty()) {
            return nullptr;
        }

        if (auto children = menu -> getChildren()) {
            for (auto item : CCArrayExt<CCNode *>(children)) {
                auto button = typeinfo_cast<CCMenuItemSpriteExtra *>(item);

                if (button && button -> m_iconType == type && sdi::compatibility::customIconName(button, type) == name) {
                    return button;
                }
            }
        }
        return nullptr;
    }

    bool isInPanel(CCNode *node, CCNode *panel) const {
        for (; node; node = node -> getParent()) {
            if (node == panel) {
                return true;
            }

            if (node == this) {
                break;
            }
        }
        return false;
    }

    bool isPanelVisible(CCNode *node) const {
        for (; node && node != this; node = node -> getParent()) {
            if (!node -> isVisible()) {
                return false;
            }
        }

        return node == this;
    }

    void discoverCustomIconBar() {
        auto panel = getChildByIDRecursive("hiimjustin000.more_icons/icon-selection-bar");
        m_fields -> customBar = typeinfo_cast<ListButtonBar *>(panel);
    }

    ListButtonBar *customIconBar() {
        if (auto direct = typeinfo_cast<ListButtonBar *>(getChildByID("hiimjustin000.more_icons/icon-selection-bar"))) {
            return direct;
        }

        auto nested = m_fields -> customBar.lock();

        return nested && isInPanel(nested.data(), this) ? nested.data() : nullptr;
    }

    bool isCustomPageVisible() {
        return isPanelVisible(customIconBar());
    }

    void parkNativeCursor(CCSprite *cursor) {
        auto holder = m_fields -> nativeCursorHolder;

        if (!holder || !cursor || cursor -> getParent() == holder) {
            return;
        }

        Ref<CCSprite> keepAlive = cursor;

        cursor -> removeFromParentAndCleanup(false);

        holder -> addChild(cursor);
    }

    void initializePrimaryCursors() {
        if (!sdi::compatibility::moreIconsAvailable()) {
            return;
        }

        auto holder = CCNode::create();
        auto cursor = CCSprite::createWithSpriteFrameName("GJ_select_001.png");
        auto fireCursor = CCSprite::createWithSpriteFrameName("GJ_select_001.png");

        if (!holder || !cursor || !fireCursor) {
            return;
        }

        // More Icons marks the native fallback after its own page updates.
        // Keep its cursor objects functional and draw our own selection.
        holder -> setVisible(false);

        addChild(holder);

        m_fields -> nativeCursorHolder = holder;

        parkNativeCursor(m_cursor1);
        parkNativeCursor(m_cursor2);

        cursor -> setScale(m_cursor1 -> getScale());
        fireCursor -> setScale(m_cursor2 -> getScale());
        cursor -> setID("p1-selection-cursor"_spr);
        fireCursor -> setID("p1-fire-selection-cursor"_spr);
        cursor -> setVisible(false);
        fireCursor -> setVisible(false);

        addChild(cursor, 101);
        addChild(fireCursor, 101);

        m_fields -> p1Cursor = cursor;
        m_fields -> p1FireCursor = fireCursor;
    }

    void updateKitCursors() {
        if (!m_fields -> m_cursor3 || !m_fields -> m_cursor4) {
            return;
        }

        parkNativeCursor(m_cursor1);
        parkNativeCursor(m_cursor2);

        auto p1Cursor = m_fields -> p1Cursor ? m_fields -> p1Cursor : m_cursor1;
        auto p1FireCursor = m_fields -> p1FireCursor ? m_fields -> p1FireCursor : m_cursor2;

        bool special = m_iconType == IconType::Special;

        auto fireBar = shipFireBar();

        m_fields -> iconPage = visiblePage(m_iconSelection);
        m_fields -> shipFirePage = visiblePage(fireBar);
        m_fields -> customPageVisible = isCustomPageVisible();

        auto customBar = customIconBar();

        m_fields -> customPage = m_fields -> customPageVisible ? visiblePage(customBar) : -1;

        if (m_fields -> customPageVisible && sdi::compatibility::moreIconsAvailable()) {
            auto menu = visiblePageMenu(customBar, m_fields -> customPage);
            auto update = [&](sdi::KitSlot slot, CCSprite *cursor, CCSprite *fireCursor) {
                placeCursor(cursor, customItem(menu, m_iconType, sdi::kits::customIcon(slot, m_iconType, true)));
                placeCursor(fireCursor, special ? customItem(menu, IconType::ShipFire, sdi::kits::customIcon(slot, IconType::ShipFire, true)) : nullptr);
            };
            update(sdi::KitSlot::P1, p1Cursor, p1FireCursor);
            update(sdi::KitSlot::P2, m_fields -> m_cursor3, m_fields -> m_cursor4);
            return;
        }

        if (m_fields -> customPageVisible) {
            placeCursor(m_fields -> m_cursor3, nullptr);
            placeCursor(m_fields -> m_cursor4, nullptr);
            return;
        }

        auto menu = isPanelVisible(m_iconSelection) ? visiblePageMenu(m_iconSelection, m_fields -> iconPage) : nullptr;

        auto fireMenu = isPanelVisible(fireBar) ? visiblePageMenu(fireBar, m_fields -> shipFirePage) : nullptr;
        auto frame = sdi::kits::frame(m_iconType);

        auto update = [&](sdi::KitSlot slot, CCSprite *cursor, CCSprite *fireCursor) {
            int tag = 0;

            if (frame) {
                tag = sdi::kits::loadEffective(slot).*frame;
            } else if (special) {
                tag = sdi::kits::readEffective(slot, sdi::kits::trail);
            } else if (m_iconType == IconType::DeathEffect) {
                tag = sdi::kits::readEffective(slot, sdi::kits::deathEffect);
            }

            auto hasCustomSelection = [slot](IconType type) {
                auto name = sdi::kits::customIcon(slot, type, true);
                // P1's selection comes from More Icons' active entry. P2's
                // saved name may outlive a removed icon or mod.
                return slot == sdi::KitSlot::P1 ? !name.empty() : sdi::compatibility::customIconAvailable(type, name);
            };
            placeCursor(cursor, menu, hasCustomSelection(m_iconType) ? 0 : tag);

            auto fireTag = special && !hasCustomSelection(IconType::ShipFire) ? sdi::kits::readEffective(slot, sdi::kits::shipFire) : 0;

            placeCursor(fireCursor, fireMenu, fireTag);
        };

        update(sdi::KitSlot::P1, p1Cursor, p1FireCursor);
        update(sdi::KitSlot::P2, m_fields -> m_cursor3, m_fields -> m_cursor4);
    }

    void followPageScroll(float) {
        auto fireBar = shipFireBar();
        auto isMoving = [](ListButtonBar *bar) {
            return bar && bar -> m_scrollLayer && bar -> m_scrollLayer -> m_pageMoving;
        };
        auto customBar = customIconBar();

        bool customVisible = isPanelVisible(customBar);
        bool moving = isMoving(m_iconSelection) || isMoving(fireBar) || (customVisible && isMoving(customBar));

        if (moving || m_fields -> pageMoving || visiblePage(m_iconSelection) != m_fields -> iconPage || visiblePage(fireBar) != m_fields -> shipFirePage || customVisible != m_fields -> customPageVisible ||
            (customVisible && visiblePage(customBar) != m_fields -> customPage)) {
            updateKitCursors();
        }

        m_fields -> pageMoving = moving;
    }

    void selectActiveKit(bool secondPlayer) {
        sdi::appearance::selectGaragePlayer(secondPlayer);
        updateKitCursors();
        updateExplodeToggle();

        if (auto arrow = m_fields -> arrow1) {
            arrow -> setVisible(!secondPlayer);
        }

        if (auto arrow = m_fields -> arrow2) {
            arrow -> setVisible(secondPlayer);
        }

        if (auto label = m_fields -> p1Label) {
            label -> setOpacity(secondPlayer ? 155 : 255);
        }

        if (auto label = m_fields -> p2Label) {
            label -> setOpacity(secondPlayer ? 255 : 155);
        }

        updateLinkButton();
    }

    void on2PToggle(CCObject *sender) {
        bool secondPlayer = static_cast<CCNode *>(sender) -> getID() == "player2-button"_spr;
        selectActiveKit(secondPlayer);

        if (secondPlayer) {
            sdi::ui::offerInitialCopy();
        }
    }

    void selectKitPreview(sdi::KitSlot slot, IconType mode) {
        selectActiveKit(slot == sdi::KitSlot::P2);
        auto frame = sdi::kits::frame(mode);

        if (!frame) {
            return;
        }

        if (m_iconType != mode) {
            GJGarageLayer::selectTab(mode);
        }

        // Follow the displayed icon to its own page without selecting a new frame in the kit.
        auto bar = m_iconSelection;
        int tag = sdi::kits::loadEffective(slot).*frame;

        if (m_iconType == mode && bar && bar -> m_pages && !isCustomPageVisible()) {
            for (unsigned i = 0; i < bar -> m_pages -> count(); ++i) {
                auto page = typeinfo_cast<CCNode *>(bar -> m_pages -> objectAtIndex(i));
                auto menu = page ? page -> getChildByType<CCMenu>(0) : nullptr;

                if (!menu || !menu -> getChildByTag(tag)) {
                    continue;
                }

                if (visiblePage(bar) != static_cast<int>(i)) {
                    bar -> goToPage(static_cast<int>(i));
                }
                break;
            }
        }
        updateKitCursors();
        updateLinkButton();
        Dispatch<GJGarageLayer *>("nylunull.different_dual_icon/garage-appearance-v1").send(this);
    }

    IconType previewMode(bool secondPlayer) const {
        return sdi::kits::garagePreviewMode(secondPlayer ? sdi::KitSlot::P2 : sdi::KitSlot::P1);
    }

    void refreshKitColors(bool secondPlayer) {
        auto preview = secondPlayer ? m_fields -> player2 : m_playerObject;

        if (!preview) {
            return;
        }

        auto slot = secondPlayer ? sdi::KitSlot::P2 : sdi::KitSlot::P1;

        if (sdi::kits::modeColorsEnabled()) {
            preview -> updateColors();
        } else {
            sdi::ui::applyPalette(preview, sdi::kits::resolvePalette(slot));
        }
    }

    void refreshKitPreview(bool secondPlayer) {
        auto slot = secondPlayer ? sdi::KitSlot::P2 : sdi::KitSlot::P1;
        auto preview = secondPlayer ? m_fields -> player2 : m_playerObject;

        if (!preview) {
            return;
        }

        auto mode = previewMode(secondPlayer);

        if (auto member = sdi::kits::frame(mode)) {
            auto kit = sdi::kits::loadEffective(slot);
            preview -> updatePlayerFrame(kit.*member, mode);
        }

        sdi::compatibility::renderCustomIcon(preview, mode, sdi::kits::customIcon(slot, mode, true));

        refreshKitColors(secondPlayer);
    }

    void openDualTools(CCObject *) {
        sdi::ui::openDualIconTools(this, m_fields -> kitHistory, [this](auto slot, auto type) {
            selectKitPreview(slot, type);
        });
    }

    std::optional<sdi::kits::Link> selectedLink() {
        if (sdi::kits::frame(m_iconType)) {
            return sdi::kits::Link::Icons;
        }

        if (m_iconType == IconType::Special || m_iconType == IconType::DeathEffect) {
            return sdi::kits::Link::Effects;
        }

        return std::nullopt;
    }

    void updateLinkButton() {
        if (!m_fields -> linkButton) {
            return;
        }

        auto link = selectedLink();

        m_fields -> linkButton -> setVisible(activeKit() == sdi::KitSlot::P2 && link && sdi::kits::isLinked(*link));
    }

    void unlinkSelection(CCObject *) {
        if (auto link = selectedLink()) {
            sdi::kits::setLink(*link, false);
        }
    }

    void onSpecial(CCObject *sender) {
        if (activeKit() == sdi::KitSlot::P2) {

            if (sdi::kits::isLinked(sdi::kits::Link::Effects)) {
                return;
            }

            sdi::kits::write(sdi::KitSlot::P2, sdi::kits::explode, static_cast<CCMenuItemToggler *>(sender) -> isOn());
        } else {
            GJGarageLayer::onSpecial(sender);
        }
        sdi::appearance::queueUpdate();
    }

    bool init() {
        sdi::appearance::selectGaragePlayer(false);

        if (!GJGarageLayer::init()) {
            return false;
        }

        if (!m_cursor1 || !m_cursor2 || !m_playerObject) {
            return true;
        }

        auto winSize = CCDirector::get() -> getWinSize();

        auto cursor3 = CCSprite::createWithSpriteFrameName("GJ_select_001.png");
        auto cursor4 = CCSprite::createWithSpriteFrameName("GJ_select_001.png");
        auto player2 = SimplePlayer::create(0);
        auto playerMenu = CCMenu::create();
        auto sprite1 = CCSprite::create("GJ_button_01.png");
        auto sprite2 = CCSprite::create("GJ_button_01.png");
        auto arrow1 = CCSprite::createWithSpriteFrameName("navArrowBtn_001.png");
        auto arrow2 = CCSprite::createWithSpriteFrameName("navArrowBtn_001.png");

        if (!cursor3 || !cursor4 || !player2 || !playerMenu || !sprite1 || !sprite2 || !arrow1 || !arrow2) {
            return true;
        }

        auto button1 = CCMenuItemSpriteExtra::create(sprite1, this, menu_selector(MyGarageLayer::on2PToggle));
        auto button2 = CCMenuItemSpriteExtra::create(sprite2, this, menu_selector(MyGarageLayer::on2PToggle));

        if (!button1 || !button2) {
            return true;
        }

        m_fields -> m_cursor3 = cursor3;
        m_fields -> m_cursor4 = cursor4;

        m_fields -> m_cursor3 -> setScale(0.85f);
        m_fields -> m_cursor3 -> setID("cursor-3"_spr);
        m_fields -> m_cursor3 -> setVisible(false);
        m_fields -> m_cursor4 -> setScale(0.85f);
        m_fields -> m_cursor4 -> setID("cursor-4"_spr);
        m_fields -> m_cursor4 -> setVisible(false);

        m_cursor1 -> setZOrder(101);
        m_cursor2 -> setZOrder(101);
        this -> addChild(m_fields -> m_cursor3, 101);
        this -> addChild(m_fields -> m_cursor4, 101);

        initializePrimaryCursors();

        sdi::ui::addCursorLabel(m_fields -> p1Cursor ? m_fields -> p1Cursor : m_cursor1, false, "c1-player-label"_spr);
        sdi::ui::addCursorLabel(m_fields -> p1FireCursor ? m_fields -> p1FireCursor : m_cursor2, false, "c2-player-label"_spr);
        sdi::ui::addCursorLabel(m_fields -> m_cursor3, true, "c3-player-label"_spr);
        sdi::ui::addCursorLabel(m_fields -> m_cursor4, true, "c4-player-label"_spr);

        sdi::ui::registerGaragePreview(m_playerObject, sdi::KitSlot::P1, previewMode(false));

        m_playerObject -> setPositionX(m_playerObject -> getPositionX() - winSize.width / 12);
        m_fields -> player2 = player2;

        sdi::ui::registerGaragePreview(m_fields -> player2, sdi::KitSlot::P2, previewMode(true));

        m_fields -> player2 -> setID("player2-icon"_spr);
        m_fields -> player2 -> setScale(1.6f);
        m_fields -> player2 -> setPosition(m_playerObject -> getPosition());
        m_fields -> player2 -> setPositionX(m_fields -> player2 -> getPositionX() + winSize.width / 6);

        if (Mod::get() -> getSavedValue<int64_t>("lasttype", 0) < 90 && Mod::get() -> getSavedValue<int64_t>("lastmode", 0) == 0) {
            Mod::get() -> setSavedValue<int64_t>("lasttype", 0);
        }

        refreshKitPreview(true);

        this -> addChild(m_fields -> player2);

        playerMenu -> setContentSize(winSize);
        playerMenu -> setPosition({0, 0});
        playerMenu -> setID("player-buttons-menu"_spr);

        this -> addChild(playerMenu);

        sprite1 -> setOpacity(0);
        sprite2 -> setOpacity(0);

        button1 -> setPosition(m_playerObject -> getPosition());
        button2 -> setPosition(m_fields -> player2 -> getPosition());
        button1 -> setContentSize({70.f, 50.f});
        button1 -> setID("player1-button"_spr);
        button2 -> setContentSize({70.f, 50.f});
        button2 -> setID("player2-button"_spr);

        playerMenu -> addChild(button1);
        playerMenu -> addChild(button2);

        auto addPlayerLabel = [this](SimplePlayer *preview, char const *caption, char const *id, ccColor3B color) {
            auto label = CCLabelBMFont::create(caption, "bigFont.fnt");

            if (!label) {
                return label;
            }

            label -> setID(fmt::format("{}/{}", Mod::get() -> getID(), id));
            label -> setScale(0.35f);
            label -> setColor(color);
            label -> setPosition(preview -> getPosition() + CCPoint{0.f, 34.f});
            addChild(label);

            return label;
        };

        m_fields -> p1Label = addPlayerLabel(m_playerObject, "P1", "p1-preview-label", {255, 255, 0});
        m_fields -> p2Label = addPlayerLabel(m_fields -> player2, "P2", "p2-preview-label", {0, 255, 255});

        if (m_fields -> p2Label) {
            m_fields -> p2Label -> setOpacity(155);
        }

        if (auto link = sdi::ui::linkSprite(15.f)) {
            auto button = CCMenuItemSpriteExtra::create(link, this, menu_selector(MyGarageLayer::unlinkSelection));
            button -> setID("unlink-current-category"_spr);
            button -> setPosition(m_fields -> player2 -> getPosition() + CCPoint{20.f, 34.f});
            playerMenu -> addChild(button);
            m_fields -> linkButton = button;
            updateLinkButton();
        }

        m_fields -> arrow1 = arrow1;
        m_fields -> arrow2 = arrow2;

        m_fields -> arrow1 -> setScale(0.4f);
        m_fields -> arrow1 -> setPosition({m_playerObject -> getPositionX() - winSize.width / 12, m_playerObject -> getPositionY()});
        m_fields -> arrow1 -> setID("arrow-1"_spr);

        m_fields -> arrow2 -> setScale(0.4f);
        m_fields -> arrow2 -> setFlipX(true);
        m_fields -> arrow2 -> setPosition({m_fields -> player2 -> getPositionX() + winSize.width / 12, m_fields -> player2 -> getPositionY()});
        m_fields -> arrow2 -> setID("arrow-2"_spr);

        m_fields -> arrow2 -> setVisible(false);

        sdi::ui::animateGarageArrow(m_fields -> arrow1, 5.f);
        sdi::ui::animateGarageArrow(m_fields -> arrow2, -5.f);

        this -> addChild(m_fields -> arrow1);
        this -> addChild(m_fields -> arrow2);

        if (auto shardsMenu = this -> getChildByID("shards-menu")) {
            if (auto icon = CCSprite::createWithSpriteFrameName("GJ_DualTools.png"_spr)) {
                if (auto sprite = createGeodeCircleButton(icon, 0.86f, CircleBaseSize::Small)) {
                    if (auto tools = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(MyGarageLayer::openDualTools))) {
                        tools -> setID("dual-icon-tools-button"_spr);
                        shardsMenu -> addChild(tools);
                    }
                }
            }
            shardsMenu -> updateLayout();
        }

        m_fields -> kitOperationListener = sdi::kits::KitOperation{}.listen([this](sdi::kits::KitPair const &before, bool undoing) {
            if (!isRunning()) {
                return;
            }

            if (!undoing) {
                m_fields -> kitHistory.push_back(before);
            }

            if (before.p1 != sdi::kits::load(sdi::KitSlot::P1)) {
                refreshKitPreview(false);
            }
        });
        m_fields -> appearanceListener = sdi::kits::AppearanceChanged{}.listen([this] {
            if (!isRunning()) {
                return;
            }

            if (sdi::kits::modeColorsEnabled()) {
                refreshKitColors(false);
            } else {
                GJGarageLayer::updatePlayerColors();
            }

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
                    showKitNotification("Dual kit saving is unavailable with this version of Icon Save.", NotificationIcon::Warning);
                }
            }
        }

        updateKitCursors();
        updateExplodeToggle();

        if (sdi::kits::modeColorsEnabled()) {
            refreshKitColors(false);
        }
        schedule(schedule_selector(MyGarageLayer::followPageScroll));

        return true;
    }

    void setupPage(int page, IconType type) {
        GJGarageLayer::setupPage(page, type);
        discoverCustomIconBar();
        updateKitCursors();
        updateExplodeToggle();
        updateLinkButton();
    }

    void onSelect(CCObject *sender) {
        sdi::appearance::queueUpdate();

        auto button = typeinfo_cast<CCMenuItemSpriteExtra *>(sender);

        if (!button) {
            return;
        }

        if (sdi::compatibility::isCustomIconButton(button)) {
            if (!isInPanel(button, customIconBar())) {
                discoverCustomIconBar();
            }

            if (!isInPanel(button, customIconBar())) {
                return GJGarageLayer::onSelect(sender);
            }

            if (activeKit() == sdi::KitSlot::P1) {
                GJGarageLayer::onSelect(sender);

                if (sdi::kits::isLinked(sdi::kits::Link::Icons)) {
                    refreshKitPreview(true);
                }

                updateKitCursors();

                return;
            }

            if (!m_fields -> player2) {
                return;
            }

            auto type = button -> m_iconType;
            auto link = sdi::kits::frame(type) ? sdi::kits::Link::Icons : sdi::kits::Link::Effects;

            if (sdi::kits::isLinked(link)) {
                sdi::ui::showLinkedHint();
                return;
            }

            auto name = sdi::compatibility::customIconName(button, type);

            if (name.empty() || !sdi::kits::frame(type)) {
                showKitNotification("This custom icon type is unavailable for P2.", NotificationIcon::Warning);
                return;
            }

            auto before = sdi::kits::capture();

            Mod::get() -> setSavedValue<int64_t>("lastmode", static_cast<int64_t>(type));
            Mod::get() -> setSavedValue<int64_t>("lasttype", static_cast<int64_t>(type));

            sdi::kits::setCustomIcon(sdi::KitSlot::P2, type, name);
            sdi::kits::finishOperation(before);

            refreshKitPreview(true);
            updateKitCursors();

            return;
        }

        if (!m_fields -> player2 || !m_fields -> m_cursor3 || !m_fields -> m_cursor4 ||
            !isInPanel(button, m_iconSelection)) {
            return GJGarageLayer::onSelect(sender);
        }

        auto manager = GameManager::get();

        int iconID = sender -> getTag();

        bool isUnlocked = manager -> isIconUnlocked(iconID, m_iconType);

        if (m_iconType == IconType::Special) {
            isUnlocked = true;
        }

        if (activeKit() == sdi::KitSlot::P2 && isUnlocked) {
            if (auto link = selectedLink(); link && sdi::kits::isLinked(*link)) {
                sdi::ui::showLinkedHint();

                return;
            }

            if (auto icon = sdi::ui::garageIcon(m_iconType)) {
                auto slot = sdi::KitSlot::P2;

                bool wasCustom = !sdi::kits::customIcon(slot, m_iconType).empty();
                if (!wasCustom && Mod::get() -> getSavedValue<int64_t>("lasttype", 0) == icon -> savedMode && sdi::kits::read(slot, icon -> field) == iconID) {
                    GJGarageLayer::showUnlockPopup(iconID, icon -> unlock);
                    return;
                }

                sdi::kits::setCustomIcon(slot, m_iconType, {});
                sdi::kits::write(slot, icon -> field, iconID);

                Mod::get() -> setSavedValue<int64_t>("lasttype", icon -> savedMode);
                Mod::get() -> setSavedValue<int64_t>("lastmode", icon -> savedMode);

                m_fields -> player2 -> setScale(icon -> scale);
            } else {
                switch (m_iconType) {
                    case IconType::Special:
                        if (static_cast<CCMenuItemSpriteExtra *>(sender) -> m_iconType == IconType::Special) {

                            if (manager -> isIconUnlocked(iconID, IconType::Special) && (Mod::get() -> getSavedValue<int64_t>("lasttype", 0) != 99 || sdi::kits::read(sdi::KitSlot::P2, sdi::kits::trail) != iconID)) {

                                sdi::kits::write(sdi::KitSlot::P2, sdi::kits::trail, iconID);
                                sdi::kits::setCustomIcon(sdi::KitSlot::P2, IconType::Special, {});

                                Mod::get() -> setSavedValue<int64_t>("lasttype", 99);
                            } else {
                                GJGarageLayer::showUnlockPopup(iconID, UnlockType::Streak);

                                return;
                            }
                        } else if (static_cast<CCMenuItemSpriteExtra *>(sender) -> m_iconType == IconType::ShipFire) {
                            if (manager -> isIconUnlocked(iconID, IconType::ShipFire) && (Mod::get() -> getSavedValue<int64_t>("lasttype", 0) != 101 || sdi::kits::read(sdi::KitSlot::P2, sdi::kits::shipFire) != iconID)) {
                                sdi::kits::write(sdi::KitSlot::P2, sdi::kits::shipFire, iconID);
                                sdi::kits::setCustomIcon(sdi::KitSlot::P2, IconType::ShipFire, {});
                                Mod::get() -> setSavedValue<int64_t>("lasttype", 101);
                            } else {
                                GJGarageLayer::showUnlockPopup(iconID, UnlockType::ShipFire);

                                return;
                            }
                        }
                        break;
                    case IconType::DeathEffect:
                        if (Mod::get() -> getSavedValue<int64_t>("lasttype", 0) != 98 || sdi::kits::read(sdi::KitSlot::P2, sdi::kits::deathEffect) != iconID) {
                            sdi::kits::write(sdi::KitSlot::P2, sdi::kits::deathEffect, iconID);
                            sdi::kits::setCustomIcon(sdi::KitSlot::P2, IconType::DeathEffect, {});
                            Mod::get() -> setSavedValue<int64_t>("lasttype", 98);
                        } else {
                            GJGarageLayer::showUnlockPopup(iconID, UnlockType::Death);
                            return;
                        }
                        break;
                    default:
                        log::warn("Garage onSelect: unsupported P2 icon type {} for item {}", static_cast<int>(m_iconType), iconID);
                        break;
                }
            }

            if (sdi::kits::frame(m_iconType)) {
                m_fields -> player2 -> updatePlayerFrame(iconID, m_iconType);
                refreshKitColors(true);
            }

        }
        else {
            GJGarageLayer::onSelect(sender);

            if (sdi::kits::modeColorsEnabled()) {
                refreshKitColors(false);
            }

            if (sdi::kits::isLinked(sdi::kits::Link::Icons)) {
                refreshKitPreview(true);
            }
        }
        updateKitCursors();
    }

    void updatePlayerColors() {
        GJGarageLayer::updatePlayerColors();

        if (sdi::kits::modeColorsEnabled()) {
            refreshKitColors(false);
        }

        refreshKitColors(true);
    }
};
