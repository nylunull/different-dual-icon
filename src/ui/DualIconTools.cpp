#include "DualIconTools.hpp"
#include "Notifications.hpp"
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/MDPopup.hpp>
#include <Geode/ui/Scrollbar.hpp>
#include <Geode/ui/Style.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <algorithm>
#include <array>

using namespace geode::prelude;
using sdi::KitSlot;
using sdi::kits::Category;
using sdi::kits::Link;

namespace {
    constexpr std::array categoryNames{"Full Kit", "Icons Only", "Colors & Glow", "Effects Only"};
    constexpr std::array linkNames{"Icons", "Primary Color", "Secondary Color", "Glow", "Effects", "Invert Linked Colors"};
    constexpr std::array linkDescriptions{
        "Use P1's icons for every mode on P2. Turn this off to restore P2's saved icons.",
        "Use P1's primary color on P2. Turn this off to restore P2's saved primary color.",
        "Use P1's secondary color on P2. Turn this off to restore P2's saved secondary color.",
        "Use P1's glow color and glow toggle on P2. Turn this off to restore P2's saved glow.",
        "Use P1's trail, ship fire, death effect and explosion toggle on P2. Turn this off to restore P2's saved effects.",
        "Linked P2 colors use the opposite P1 channel. Link both colors to invert both. Turning this off restores the normal source."
    };

    char const* playerName(KitSlot slot) { return slot == KitSlot::P1 ? "P1" : "P2"; }
    char const* categoryName(Category category) { return categoryNames[static_cast<size_t>(category)]; }

    void copyKit(KitSlot from, Category category) {
        auto to = from == KitSlot::P1 ? KitSlot::P2 : KitSlot::P1;
        auto before = sdi::kits::capture();
        sdi::kits::copy(from, to, category);
        if (sdi::kits::finishOperation(before)) {
            showKitNotification(fmt::format("{} copied to {}.", categoryName(category), playerName(to)), NotificationIcon::Success);
        } else {
            showKitNotification("The selected kit values already match.", NotificationIcon::Info);
        }
    }

    constexpr std::array copyContents{
        "Icons, general and mode colors, glow and effects", "All nine icon modes", "General and per-mode colors and glow",
        "Trail, ship fire and death effects",
    };

    constexpr ccColor3B headingColor{255, 210, 92};
    constexpr CCSize optionButtonSize{68.f, 23.f};
    constexpr CCSize modalButtonSize{92.f, 27.f};

    class ToolsPopup : public GeodePopup {
    protected:
        ccColor3B secondaryText() const {
            return isGeodeTheme() ? ccColor3B{187, 179, 207} : ccColor3B{255, 222, 180};
        }

        NineSlice* panel(CCSize size, unsigned char opacity) {
            auto shape = NineSlice::create("square02b_small.png", {}, {7.f, 7.f, 7.f, 7.f});
            shape->setContentSize(size);
            shape->setColor({0, 0, 0});
            shape->setOpacity(opacity);
            return shape;
        }

        CCLabelBMFont* label(CCNode* parent, char const* text, CCPoint pos, float scale, bool left = false) {
            auto node = CCLabelBMFont::create(text, "bigFont.fnt");
            if (left) node->setAnchorPoint({0.f, 0.5f});
            node->setPosition(pos);
            node->setScale(scale);
            parent->addChild(node);
            return node;
        }

        Button* control(CCNode* parent, CCNode* face, CCPoint position, CCSize limit, char const* id,
            Button::ButtonCallback callback, bool scrollable = false) {
            limitNodeSize(face, limit, 1.f, 0.f);
            auto button = Button::createWithNode(face, std::move(callback));
            button->setContentSize(face->getScaledContentSize());
            face->setPosition(button->getContentSize() / 2.f);
            button->setID(fmt::format("{}/{}", Mod::get()->getID(), id));
            button->setPosition(position);
            button->setScaleMultiplier(1.04f);
            if (scrollable) button->setSwallowTouches(false);
            parent->addChild(button);
            return button;
        }

        Button* textButton(CCNode* parent, char const* text, CCPoint position, CCSize size,
            GeodeButtonSprite style, char const* id, Button::ButtonCallback callback, bool scrollable = false,
            bool gold = false) {
            auto texture = getGeodeButtonSpriteName(style);
            auto face = ButtonSprite::create(text, static_cast<int>(size.width), true, gold ? "goldFont.fnt" : "bigFont.fnt",
                texture.c_str(), size.height, scrollable ? 0.65f : 0.76f);
            return control(parent, face, position, size, id, std::move(callback), scrollable);
        }

        Button* actionButton(CCNode* parent, char const* text, char const* iconName, CCPoint position, CCSize size,
            GeodeButtonSprite style, char const* id, Button::ButtonCallback callback, bool scrollable = false) {
            auto frame = iconName ? CCSpriteFrameCache::get()->spriteFrameByName(iconName) : nullptr;
            auto icon = frame ? CCSprite::createWithSpriteFrame(frame) : nullptr;
            auto face = createGeodeButton(icon, text, style);
            auto bounds = face->getContentSize();
            // Keep Geode's icon and label layout centered in a shared button size.
            auto width = size.width * bounds.height / size.height;
            auto shift = (width - bounds.width) / 2.f;
            face->setContentSize({width, bounds.height});
            auto background = face->getBg();
            background->setContentSize(face->getContentSize() / background->getScale());
            background->setPosition(face->getContentSize() / 2.f);
            face->getLabel()->setPositionX(face->getLabel()->getPositionX() + shift);
            if (icon) icon->setPositionX(icon->getPositionX() + shift);
            return control(parent, face, position, size, id, std::move(callback), scrollable);
        }
    };

    class ConfirmPopup : public ToolsPopup {
        geode::Function<void()> m_confirm;

        bool init(std::string title, std::string heading, std::string detail, std::string note, char const* verb,
            GeodeButtonSprite style, geode::Function<void()> confirm) {
            auto width = std::min(318.f, CCDirector::get()->getWinSize().width - 44.f);
            if (!ToolsPopup::init(width, 162.f, GeodePopupStyle::Alt)) return false;

            m_confirm = std::move(confirm);
            m_noElasticity = true;
            setTitle(std::move(title));
            auto center = width / 2.f;
            auto summaryWidth = width - 44.f;
            auto summary = panel({summaryWidth, 66.f}, 70);
            summary->setPosition({center, 85.f});
            m_mainLayer->addChild(summary);
            auto addLine = [&](std::string const& text, float y, float scale, ccColor3B color) {
                auto line = label(summary, text.c_str(), {summaryWidth / 2.f, y}, scale);
                line->setColor(color);
                line->limitLabelWidth(summaryWidth - 20.f, scale, 0.23f);
            };
            addLine(heading, note.empty() ? 45.f : 49.f, 0.49f, {255, 255, 255});
            addLine(detail, note.empty() ? 22.f : 30.f, 0.36f, {255, 255, 255});
            if (!note.empty()) addLine(note, 14.f, 0.31f, secondaryText());

            actionButton(m_mainLayer, "Cancel", nullptr, {center - 53.f, 27.f}, modalButtonSize,
                GeodeButtonSprite::Default, "cancel", [this](auto sender) { onClose(sender); });
            actionButton(m_mainLayer, verb, nullptr, {center + 53.f, 27.f}, modalButtonSize,
                style, "confirm", [this](auto sender) {
                    auto confirm = std::move(m_confirm);
                    onClose(sender);
                    confirm();
                });
            return true;
        }

    public:
        static void open(std::string title, std::string heading, std::string detail, std::string note, char const* verb,
            GeodeButtonSprite style, geode::Function<void()> confirm) {
            auto popup = new ConfirmPopup();
            if (popup->init(std::move(title), std::move(heading), std::move(detail), std::move(note), verb,
                    style, std::move(confirm))) {
                popup->autorelease();
                popup->show();
            } else {
                delete popup;
            }
        }
    };

    void requestCopy(KitSlot from, Category category) {
        ConfirmPopup::open(from == KitSlot::P1 ? "Copy P1 to P2?" : "Copy P2 to P1?", categoryName(category),
            copyContents[static_cast<size_t>(category)], "P2's active links stay enabled.", "Copy",
            GeodeButtonSprite::Enable, [from, category] { copyKit(from, category); });
    }

    class DualIconTools : public ToolsPopup {
        enum class Section { Copy, Sync };

        static constexpr float viewportHeight = 132.f;
        static constexpr float captionHeight = 20.f;
        static constexpr float headerHeight = 23.f;
        static constexpr float copyRowHeight = 32.f;
        static constexpr float copyHintHeight = 25.f;
        static constexpr float linkRowHeight = 29.f;
        static constexpr float resetRowHeight = 32.f;

        Ref<GJGarageLayer> m_garage;
        sdi::ui::SelectGaragePreview m_selectPreview;
        sdi::kits::KitHistory* m_history = nullptr;
        SimplePlayer* m_p1 = nullptr;
        SimplePlayer* m_p2 = nullptr;
        std::array<CCLabelBMFont*, 2> m_previewHeadings{};
        Button* m_undo = nullptr;
        ScrollLayer* m_list = nullptr;
        CCNode* m_rows = nullptr;
        Scrollbar* m_scrollbar = nullptr;
        IconType m_p2Mode = IconType::Cube;
        KitSlot m_copySource = KitSlot::P1;
        std::array<Button*, linkNames.size()> m_checks{};
        std::array<bool, 2> m_expanded{false, false};
        geode::comm::ListenerHandle m_listener;

        IconType modeFor(KitSlot slot) const {
            auto mode = slot == KitSlot::P1 ? GameManager::get()->m_playerIconType : m_p2Mode;
            return sdi::kits::frame(mode) ? mode : IconType::Cube;
        }

        void selectPreview(KitSlot slot) {
            auto mode = modeFor(slot);
            bool sourceChanged = slot != m_copySource;
            m_copySource = slot;
            m_selectPreview(slot, mode);
            refreshKits();
            if (sourceChanged) rebuildList();
        }

        void updatePreview(SimplePlayer* preview, KitSlot slot, IconType mode) {
            auto kit = sdi::kits::loadEffective(slot);
            auto frame = sdi::kits::frame(mode);
            preview->updatePlayerFrame(kit.*frame, mode);
            auto gm = GameManager::get();
            auto palette = sdi::kits::resolvePalette(slot, mode);
            preview->setColor(gm->colorForIdx(palette.primary));
            preview->setSecondColor(gm->colorForIdx(palette.secondary));
            preview->enableCustomGlowColor(gm->colorForIdx(palette.glowColor));
            preview->m_hasGlowOutline = palette.glow;
            preview->updateColors();

            auto center = preview->getParent()->getContentSize() / 2.f + CCPoint{0.f, -9.f};
            auto scale = 0.86f;
            if (auto layer = preview->m_firstLayer; layer && layer->isVisible()) {
                auto bounds = layer->boundingBox();
                if (bounds.size.width > 0.f && bounds.size.height > 0.f) {
                    scale = std::min({scale, 42.f / bounds.size.width, 29.f / bounds.size.height});
                    center -= CCPoint{bounds.getMidX(), bounds.getMidY()} * scale;
                }
            }
            preview->setScale(scale);
            preview->setPosition(center);
        }

        void refreshKits() {
            updatePreview(m_p1, KitSlot::P1, modeFor(KitSlot::P1));
            updatePreview(m_p2, KitSlot::P2, modeFor(KitSlot::P2));
            for (size_t i = 0; i < m_previewHeadings.size(); ++i) {
                auto slot = static_cast<KitSlot>(i);
                bool active = slot == m_copySource;
                auto heading = m_previewHeadings[i];
                auto title = active ? fmt::format("{}  Active", playerName(slot)) : std::string(playerName(slot));
                heading->setString(title.c_str());
                heading->setColor(active ? headingColor : secondaryText());
            }
            if (m_undo) {
                auto enabled = !m_history->empty();
                m_undo->setEnabled(enabled);
                m_undo->setOpacity(enabled ? 255 : 110);
            }
        }

        SimplePlayer* addPreview(CCNode* strip, float x, KitSlot slot) {
            auto card = CCNode::create();
            float width = std::min(124.f, strip->getContentWidth() / 2.f - 42.f);
            card->setContentSize({width, 58.f});
            card->setAnchorPoint({.5f, .5f});
            auto heading = label(card, playerName(slot), {width / 2.f, 46.f}, 0.38f);
            m_previewHeadings[static_cast<size_t>(slot)] = heading;
            auto preview = SimplePlayer::create(1);
            card->addChild(preview);
            control(strip, card, {x, 29.f}, {width, 58.f},
                slot == KitSlot::P1 ? "select-p1-preview" : "select-p2-preview",
                [this, slot](auto) { selectPreview(slot); });
            return preview;
        }

        void addUndo() {
            auto arrow = CCSprite::create("undo-arrow.png"_spr);
            if (!arrow) return;
            auto sprite = createGeodeCircleButton(arrow, 1.f, CircleBaseSize::Small);
            if (!sprite) return;
            m_undo = control(m_mainLayer, sprite, {m_size.width - 6.f, 6.f}, {35.f, 35.f},
                "undo-last-change", [this](auto) { sdi::kits::undo(*m_history); });
            m_undo->setCascadeOpacityEnabled(true);
        }

        CCLayerColor* addRow(float& top, float height, unsigned char shade) {
            auto tint = isGeodeTheme() ? ccColor3B{14, 12, 23} : ccColor3B{38, 21, 10};
            auto row = CCLayerColor::create({tint.r, tint.g, tint.b, shade}, m_list->getContentWidth(), height);
            row->setPosition({0.f, top - height});
            m_rows->addChild(row);
            top -= height;
            return row;
        }

        void infoButton(CCNode* parent, CCPoint position, char const* id, char const* title, char const* description) {
            auto icon = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
            if (!icon) return;
            control(parent, icon, position, {15.f, 15.f}, id, [title, description](auto) {
                MDPopup::create(true, title, description, "OK")->show();
            }, true);
        }

        void addSection(float& top, Section section, char const* title, char const* id,
            ccColor3B titleColor = {255, 255, 255}, unsigned char shade = 42) {
            auto row = addRow(top, headerHeight, shade);
            auto accent = CCLayerColor::create({255, 255, 255, 190}, 2.f, headerHeight - 8.f);
            accent->setPosition({5.f, 4.f});
            row->addChild(accent);
            auto width = row->getContentWidth();
            auto heading = label(row, title, {13.f, headerHeight / 2.f}, 0.34f, true);
            heading->setColor(titleColor);
            heading->limitLabelWidth(width - (section == Section::Copy ? 85.f : 55.f), 0.34f, 0.24f);
            if (section == Section::Copy) {
                infoButton(row, {width - 48.f, headerHeight / 2.f}, "copy-info", "Copy kits",
                    "Copies the selected category once from the active player to the other player, replacing the destination's saved values. You will be asked to confirm. P2's active links stay enabled.");
            }

            auto expanded = m_expanded[static_cast<size_t>(section)];
            auto toggle = [this, section](auto) {
                // Rebuild after the clicked control has finished handling its touch.
                Loader::get()->queueInMainThread([weak = WeakRef(this), section] {
                    if (auto popup = weak.lock(); popup && popup->isRunning()) {
                        auto& open = popup->m_expanded[static_cast<size_t>(section)];
                        open = !open;
                        popup->rebuildList();
                    }
                });
            };
            auto position = CCPoint{width - 20.f, headerHeight / 2.f};
            if (auto arrow = GeodeSquareSprite::createWithSpriteFrameName("navArrowBtn_001.png")) {
                arrow->getTopSprite()->setRotation(expanded ? 270.f : 90.f);
                control(row, arrow, position, {18.f, 18.f}, id, toggle, true);
            } else {
                textButton(row, expanded ? "-" : "+", position, {18.f, 18.f}, GeodeButtonSprite::Default,
                    id, toggle, true);
            }
        }

        void addCopyRows(float& top) {
            auto to = m_copySource == KitSlot::P1 ? KitSlot::P2 : KitSlot::P1;
            auto hint = fmt::format("{} is active. Copy goes to {}. Select the {} preview to reverse.",
                playerName(m_copySource), playerName(to), playerName(to));
            auto hintRow = addRow(top, copyHintHeight, 65);
            auto hintLabel = label(hintRow, hint.c_str(), {14.f, copyHintHeight / 2.f}, 0.33f, true);
            hintLabel->setColor(secondaryText());
            hintLabel->limitLabelWidth(hintRow->getContentWidth() - 24.f, 0.33f, 0.27f);

            for (size_t i = 0; i < categoryNames.size(); ++i) {
                auto row = addRow(top, copyRowHeight, i % 2 == 0 ? 30 : 65);
                auto width = row->getContentWidth();
                auto title = label(row, categoryNames[i], {14.f, 21.f}, 0.36f, true);
                title->limitLabelWidth(width - 112.f, 0.36f, 0.25f);
                auto detail = label(row, copyContents[i], {14.f, 9.f}, 0.26f, true);
                detail->setColor(secondaryText());
                detail->limitLabelWidth(width - 112.f, 0.26f, 0.20f);
                auto category = static_cast<Category>(i);
                auto id = fmt::format("copy-category-{}", i);
                actionButton(row, "Copy", nullptr, {width - 48.f, copyRowHeight / 2.f}, optionButtonSize, GeodeButtonSprite::Default,
                    id.c_str(), [this, category](auto) { requestCopy(m_copySource, category); }, true);
            }
        }

        static CCSprite* checkSprite(bool linked) {
            return CCSprite::createWithSpriteFrameName(linked ? "GJ_checkOn_001.png" : "GJ_checkOff_001.png");
        }

        void refreshLinks() {
            for (size_t i = 0; i < m_checks.size(); ++i) {
                if (!m_checks[i]) continue;
                auto linked = sdi::kits::isLinked(static_cast<Link>(i));
                auto face = checkSprite(linked);
                limitNodeSize(face, {23.f, 23.f}, 1.f, 0.f);
                m_checks[i]->setDisplayNode(face);
            }
        }

        void addSyncRows(float& top) {
            for (size_t i = 0; i < linkNames.size(); ++i) {
                auto row = addRow(top, linkRowHeight, i % 2 == 0 ? 30 : 65);
                auto width = row->getContentWidth();
                auto link = static_cast<Link>(i);
                auto name = label(row, linkNames[i], {14.f, linkRowHeight / 2.f}, 0.36f, true);
                name->limitLabelWidth(width - 85.f, 0.36f, 0.25f);
                auto infoID = fmt::format("sync-info-{}", i);
                infoButton(row, {width - 48.f, linkRowHeight / 2.f}, infoID.c_str(), linkNames[i], linkDescriptions[i]);
                auto id = fmt::format("sync-{}", i);
                m_checks[i] = control(row, checkSprite(sdi::kits::isLinked(link)), {width - 21.f, linkRowHeight / 2.f},
                    {23.f, 23.f}, id.c_str(), [link](auto) { sdi::kits::setLink(link, !sdi::kits::isLinked(link)); }, true);
            }
            auto row = addRow(top, 25.f, 55);
            auto hint = label(row, "Inversion swaps the source of linked colors.", {14.f, 12.5f}, 0.30f, true);
            hint->setColor(secondaryText());
            hint->limitLabelWidth(row->getContentWidth() - 28.f, 0.30f, 0.20f);
        }

        void rebuildList() {
            auto offset = m_list->getScrollFromTop();
            m_list->m_scrollDecay = 0.f;
            m_list->m_scrolling = false;
            m_list->unschedule(schedule_selector(CCScrollLayerExt::updateScrollDecay));
            auto expandedHeight = (m_expanded[static_cast<size_t>(Section::Copy)]
                ? copyHintHeight + copyRowHeight * categoryNames.size() : 0.f)
                + (m_expanded[static_cast<size_t>(Section::Sync)]
                    ? linkRowHeight * linkNames.size() + 25.f : 0.f);
            auto height = 2.f * headerHeight + captionHeight + resetRowHeight + expandedHeight;
            const auto width = m_list->getContentWidth();
            auto content = m_list->m_contentLayer;
            content->stopAllActions();
            m_checks.fill(nullptr);
            content->removeAllChildrenWithCleanup(true);
            content->setContentSize({width, std::max(height, viewportHeight)});
            // Keep rows together so GenericContentLayer does not cull each row while scrolling.
            m_rows = CCNode::create();
            m_rows->setAnchorPoint({0.f, 0.f});
            m_rows->setContentSize(content->getContentSize());
            content->addChild(m_rows);
            auto top = content->getContentHeight();
            auto to = m_copySource == KitSlot::P1 ? KitSlot::P2 : KitSlot::P1;
            auto copyTitle = fmt::format("Copy {} to {}", playerName(m_copySource), playerName(to));
            addSection(top, Section::Copy, copyTitle.c_str(), "copy-active-kit");
            if (m_expanded[static_cast<size_t>(Section::Copy)]) addCopyRows(top);
            addSection(top, Section::Sync, "Shared Appearance", "synchronization");
            if (m_expanded[static_cast<size_t>(Section::Sync)]) addSyncRows(top);
            auto dangerCaption = addRow(top, captionHeight, 64);
            dangerCaption->setColor({0, 0, 0});
            label(dangerCaption, "DANGER ZONE", {13.f, captionHeight / 2.f}, 0.32f, true)
                ->setColor({255, 133, 110});
            {
                auto centerY = resetRowHeight / 2.f;
                auto reset = addRow(top, resetRowHeight, 20);
                auto description = label(reset, "Reset P2 Kit", {14.f, centerY}, 0.36f, true);
                description->limitLabelWidth(width - 130.f, 0.36f, 0.25f);
                infoButton(reset, {width - 94.f, centerY}, "reset-info", "Reset P2 Kit",
                    "Restore P2's saved icons, colors, glow and effects to their defaults. Active links stay enabled. You will be asked to confirm.");
                actionButton(reset, "Reset", nullptr, {width - 48.f, centerY}, optionButtonSize,
                    GeodeButtonSprite::Delete, "reset-p2", [](auto) {
                        ConfirmPopup::open("Reset P2?", "Restore P2's defaults", "Icons, general and mode colors, glow and effects",
                            "P2's active links stay enabled.", "Reset", GeodeButtonSprite::Delete, [] {
                                auto changed = sdi::kits::resetP2();
                                showKitNotification(changed ? "P2 kit reset." : "P2 already uses the defaults.",
                                    changed ? NotificationIcon::Success : NotificationIcon::Info);
                            });
                    }, true);
            }

            m_scrollbar->setVisible(height > viewportHeight);
            m_list->scrollToFromTop(std::clamp(offset, 0.f, std::max(0.f, height - viewportHeight)));
            // Recalculate child visibility after the content layer is resized and positioned.
            content->setPosition(content->getPosition());
        }

        bool init(GJGarageLayer* garage, sdi::kits::KitHistory& history, IconType p2Mode,
            sdi::ui::SelectGaragePreview selectPreview) {
            auto width = std::min(476.f, CCDirector::get()->getWinSize().width - 44.f);
            if (!ToolsPopup::init(width, 280.f)) return false;
            m_noElasticity = true;
            setTitle("Dual Icon Tools");
            m_garage = garage;
            m_selectPreview = std::move(selectPreview);
            m_history = &history;
            m_p2Mode = p2Mode;

            auto stripWidth = std::min(width - 48.f, 316.f);
            auto previewStrip = panel({stripWidth, 58.f}, 72);
            previewStrip->setPosition({width / 2.f, 211.f});
            m_mainLayer->addChild(previewStrip);
            auto secondActive = Mod::get()->getSavedValue<bool>("2pselected", false);
            m_copySource = secondActive ? KitSlot::P2 : KitSlot::P1;
            m_p1 = addPreview(previewStrip, stripWidth * 0.25f, KitSlot::P1);
            m_p2 = addPreview(previewStrip, stripWidth * 0.75f, KitSlot::P2);
            if (auto sprite = CCSprite::create("GJ_2PSwapBtn.png"_spr)) {
                auto swap = createGeodeCircleButton(sprite, 1.f, CircleBaseSize::Medium);
                control(m_mainLayer, swap, {width / 2.f, 209.f}, {35.f, 35.f},
                    "swap-kits", [](auto) { sdi::kits::swap(); });
            }
            if (auto gear = CCSprite::createWithSpriteFrameName("geode.loader/settings.png")) {
                auto face = CircleButtonSprite::create(gear, CircleBaseColor::DarkPurple, CircleBaseSize::Medium);
                auto settings = control(m_mainLayer, face, {width - 3.f, m_size.height - 3.f},
                    m_closeBtn->getScaledContentSize(), "mod-settings-button", [](auto) {
                        geode::openSettingsPopup(Mod::get(), false);
                    });
                settings->setZOrder(100);
            }
            addUndo();
            refreshKits();

            CCSize listSize{width - 62.f, viewportHeight};
            auto listCenter = CCPoint{width / 2.f - 6.f, 90.f};
            auto blockCenter = listCenter + CCPoint{0.f, captionHeight / 2.f};
            auto blockSize = listSize + CCSize{0.f, captionHeight};
            auto background = panel(blockSize, 69);
            background->setPosition(blockCenter);
            m_mainLayer->addChild(background);
            auto caption = CCLayerColor::create({0, 0, 0, 64}, listSize.width, captionHeight);
            caption->setPosition({listCenter.x - listSize.width / 2.f, listCenter.y + listSize.height / 2.f});
            m_mainLayer->addChild(caption);
            label(caption, "KIT MANAGEMENT", {13.f, captionHeight / 2.f}, 0.32f, true)->setColor(headingColor);
            m_list = ScrollLayer::create(listSize);
            m_list->setID("kit-settings-list");
            m_list->setPosition(listCenter);
            m_list->setTouchEnabled(true);
            m_list->setStealingTouches(true);
            m_mainLayer->addChild(m_list);
            auto borders = createGeodeListBorders(blockSize);
            borders->setPosition(blockCenter);
            m_mainLayer->addChild(borders);
            m_scrollbar = Scrollbar::create(m_list);
            m_scrollbar->setPosition({listCenter.x + listSize.width / 2.f + 10.f, listCenter.y});
            m_mainLayer->addChild(m_scrollbar);
            rebuildList();
            m_list->scrollToTop();

            m_listener = sdi::kits::AppearanceChanged{}.listen([this] {
                refreshKits();
                refreshLinks();
            });
            return true;
        }

    public:
        static DualIconTools* create(GJGarageLayer* garage, sdi::kits::KitHistory& history, IconType p2Mode,
            sdi::ui::SelectGaragePreview selectPreview) {
            auto popup = new DualIconTools();
            if (popup->init(garage, history, p2Mode, std::move(selectPreview))) {
                popup->autorelease();
                return popup;
            }
            delete popup;
            return nullptr;
        }
    };
}

void sdi::ui::openDualIconTools(GJGarageLayer* garage, kits::KitHistory& history, IconType p2Mode,
    SelectGaragePreview selectPreview) {
    if (auto popup = DualIconTools::create(garage, history, p2Mode, std::move(selectPreview))) popup->show();
}

void sdi::ui::offerInitialCopy() {
    auto mod = Mod::get();
    constexpr auto key = "offered-initial-p2-copy";
    if (mod->getSavedValue<bool>(key, false) || kits::hasSavedP2Kit()) return;

    mod->setSavedValue(key, true);
    ConfirmPopup::open("Start P2 from P1?", "Use P1's kit as a starting point", copyContents[0],
        "P2 can still be customized afterwards.", "Copy Kit", GeodeButtonSprite::Enable, [] {
            if (!kits::hasSavedP2Kit()) copyKit(KitSlot::P1, Category::All);
        });
}

void sdi::ui::showLinkedHint() {
    showKitNotification("Tap the chain to unlink this option from P1.", NotificationIcon::Info);
}

CCSprite* sdi::ui::linkSprite(float size) {
    auto cache = CCSpriteFrameCache::get();
    auto frame = cache->spriteFrameByName("gj_linkBtn_001.png");
    if (!frame) frame = cache->spriteFrameByName("d_link_01_001.png");
    if (!frame) return nullptr;

    auto sprite = CCSprite::createWithSpriteFrame(frame);
    auto bounds = sprite->getContentSize();
    sprite->setScale(size / std::max(bounds.width, bounds.height));
    return sprite;
}
