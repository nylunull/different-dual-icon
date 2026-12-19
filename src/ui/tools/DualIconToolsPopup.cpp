#include "DualIconToolsPopup.hpp"
#include <Geode/ui/GeodeUI.hpp>
#include <algorithm>

namespace sdi::ui::tools {
    void DualIconTools::addUndo() {
        auto arrow = CCSprite::createWithSpriteFrameName("undo-arrow.png"_spr);

        if (!arrow) {
            return;
        }

        auto sprite = createGeodeCircleButton(arrow, 1.f, CircleBaseSize::Small);

        if (!sprite) {
            return;
        }

        m_undo = control(m_mainLayer, sprite, {m_size.width - 6.f, 6.f}, {35.f, 35.f}, "undo-last-change", [this](auto) { sdi::kits::undo(*m_history); });

        if (m_undo) {
            m_undo -> setCascadeOpacityEnabled(true);
        }
    }

    ccColor4B DualIconTools::captionFill() const {
        return isGeodeTheme() ? ccColor4B{24, 22, 33, 255} : ccColor4B{47, 29, 15, 255};
    }

    void DualIconTools::updatePinnedTitle(float) {
        auto rise = std::clamp(m_list -> getScrollFromTop() - m_dangerOffset, 0.f, captionHeight);
        auto centerY = captionHeight / 2.f;
        m_managementTitle -> setPositionY(centerY + rise);
        m_dangerTitle -> setPositionY(centerY + rise - captionHeight);
    }

    bool DualIconTools::init(GJGarageLayer *garage, sdi::kits::KitHistory &history, sdi::ui::SelectGaragePreview selectPreview) {
        auto winSize = CCDirector::get() -> getWinSize();
        auto width = std::min(476.f, winSize.width - 44.f);

        constexpr float height = 280.f;

        if (!ToolsPopup::init(width, height)) {
            return false;
        }

        m_noElasticity = true;

        setTitle("Dual Icon Tools");
        setID("dual-icon-tools-popup"_spr);

        m_garage = garage;
        m_selectPreview = std::move(selectPreview);
        m_history = &history;

        auto stripWidth = std::min(width - 48.f, 316.f);
        auto previewStrip = panel({stripWidth, 58.f}, 72);

        if (!previewStrip) {
            return false;
        }

        previewStrip -> setID("kit-preview-strip"_spr);

        constexpr float previewY = 211.f;

        previewStrip -> setPosition({width / 2.f, previewY});

        m_mainLayer -> addChild(previewStrip);

        auto secondActive = Mod::get() -> getSavedValue<bool>("2pselected", false);

        m_copySource = secondActive ? KitSlot::P2 : KitSlot::P1;
        m_p1 = addPreview(previewStrip, stripWidth * 0.25f, KitSlot::P1);
        m_p2 = addPreview(previewStrip, stripWidth * 0.75f, KitSlot::P2);

        if (!m_p1 || !m_p2) {
            return false;
        }

        if (auto sprite = CCSprite::createWithSpriteFrameName("GJ_2PSwapBtn.png"_spr)) {
            auto swap = createGeodeCircleButton(sprite, 1.f, CircleBaseSize::Medium);
            control(m_mainLayer, swap, {width / 2.f, previewY - 2.f}, {35.f, 35.f}, "swap-kits", [](auto) { sdi::kits::swap(); });
        }

        auto loaderMod = Loader::get() -> getInstalledMod("geode.loader");

        // @geode-ignore(unknown-resource)
        auto gearName = loaderMod ? loaderMod -> expandSpriteName("settings.png") : std::string{};
        auto gear = gearName.empty() ? nullptr : CCSpriteFrameCache::get() -> spriteFrameByName(gearName.c_str());
        auto face = gear ? createGeodeCircleButton(CCSprite::createWithSpriteFrame(gear)) : nullptr;
        auto openSettings = [](auto) { geode::openSettingsPopup(Mod::get(), false); };
        auto position = CCPoint {width - 3.f, m_size.height - 3.f};

        Button *settings = nullptr;

        if (face) {
            settings = control(m_mainLayer, face, position, m_closeBtn -> getScaledContentSize(), "mod-settings-button", openSettings);
        } else {
            settings = textButton(m_mainLayer, "Settings", {width - 30.f, m_size.height - 12.f}, {55.f, 18.f}, GeodeButtonSprite::Default, "mod-settings-button", openSettings);
        }

        if (settings) {
            settings -> setZOrder(100);
        }

        addUndo();
        refreshKits();

        CCSize listSize{width - 62.f, viewportHeight};

        auto listCenter = CCPoint{width / 2.f - 6.f, 90.f};
        auto panelSize = listSize + CCSize{0.f, captionHeight};
        auto panelCenter = listCenter + CCPoint{0.f, captionHeight / 2.f};
        auto background = panel(panelSize, 69);

        m_list = ScrollLayer::create(listSize);
        auto caption = CCLayerColor::create(captionFill(), listSize.width, captionHeight);

        if (!background || !m_list || !caption) {
            return false;
        }

        background -> setPosition(panelCenter);
        m_mainLayer -> addChild(background);

        m_list -> setID("kit-settings-list"_spr);
        m_list -> setPosition(listCenter);
        m_list -> setTouchEnabled(true);
        m_list -> setStealingTouches(true);
        m_mainLayer -> addChild(m_list);

        caption -> setID("kit-settings-pinned-title"_spr);
        caption -> setPosition({listCenter.x - listSize.width / 2.f, listCenter.y + listSize.height / 2.f});
        m_mainLayer -> addChild(caption);

        auto stencil = CCLayerColor::create({255, 255, 255, 255}, listSize.width, captionHeight);
        auto titles = stencil ? CCClippingNode::create(stencil) : nullptr;

        if (!titles) {
            return false;
        }

        caption -> addChild(titles);

        m_managementTitle = label(titles, "KIT MANAGEMENT", {13.f, captionHeight / 2.f}, 0.32f, true);
        m_managementTitle -> setColor(headingColor);
        m_dangerTitle = label(titles, "DANGER ZONE", {13.f, -captionHeight / 2.f}, 0.32f, true);
        m_dangerTitle -> setColor(dangerHeadingColor);

        if (auto borders = createGeodeListBorders(panelSize)) {
            borders -> setPosition(panelCenter);
            m_mainLayer -> addChild(borders);
        }

        m_scrollbar = Scrollbar::create(m_list);

        if (!m_scrollbar) {
            return false;
        }

        m_scrollbar -> setID("kit-settings-scrollbar"_spr);
        m_scrollbar -> setPosition({listCenter.x + listSize.width / 2.f + 10.f, listCenter.y});
        m_mainLayer -> addChild(m_scrollbar);

        rebuildList();

        m_list -> scrollToTop();

        updatePinnedTitle(0.f);
        schedule(schedule_selector(DualIconTools::updatePinnedTitle));

        m_listener = sdi::kits::AppearanceChanged{}.listen([this] {
            refreshKits();
            refreshLinks();
        });

        return true;
    }

    DualIconTools *DualIconTools::create(GJGarageLayer *garage, sdi::kits::KitHistory &history, sdi::ui::SelectGaragePreview selectPreview) {
        auto popup = new DualIconTools();

        if (popup -> init(garage, history, std::move(selectPreview))) {
            popup -> autorelease();

            return popup;
        }

        delete popup;

        return nullptr;
    }
}
