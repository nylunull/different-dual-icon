#include "DualIconToolsPopup.hpp"
#include <Geode/ui/MDPopup.hpp>
#include <algorithm>

namespace sdi::ui::tools {
    CCLayerColor *DualIconTools::addRow(float &top, float height, unsigned char shade) {
        auto tint = isGeodeTheme() ? ccColor3B{14, 12, 23} : ccColor3B{38, 21, 10};
        auto row = CCLayerColor::create({tint.r, tint.g, tint.b, shade}, m_rows -> getContentWidth(), height);

        row -> setPosition({0.f, top - height});

        m_rows -> addChild(row);

        top -= height;

        return row;
    }

    void DualIconTools::infoButton(CCNode *parent, CCPoint position, char const *id, char const *title, char const *description) {
        auto icon = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");

        if (!icon) {
            return;
        }

        control(parent, icon, position, {15.f, 15.f}, id, [title, description](auto) { MDPopup::create(true, title, description, "OK") -> show(); }, true);
    }

    void DualIconTools::addSection(float &top, Section section, char const *title, char const *id, ccColor3B titleColor, unsigned char shade) {
        auto row = addRow(top, headerHeight, shade);
        auto accent = CCLayerColor::create({255, 255, 255, 190}, 2.f, headerHeight - 8.f);

        accent -> setPosition({5.f, 4.f});
        row -> addChild(accent);

        auto width = row -> getContentWidth();
        auto heading = label(row, title, {13.f, headerHeight / 2.f}, 0.34f, true);

        heading -> setColor(titleColor);
        heading -> limitLabelWidth(width - (section == Section::Copy ? 85.f : 55.f), 0.34f, 0.24f);

        if (section == Section::Copy) {
            constexpr auto description = "Copies the selected category once from the active player to the other player, replacing the destination's saved values. You will be asked to confirm. A full P1-to-P2 copy turns off P2 links.";
            infoButton(row, {width - 48.f, headerHeight / 2.f}, "copy-info", "Copy kits", description);
        }

        auto expanded = m_expanded[static_cast<size_t>(section)];

        auto toggle = [this, section](auto) {
            // Rebuild after the clicked control has finished handling its touch.
            Loader::get() -> queueInMainThread([weak = WeakRef(this), section] {
                if (auto popup = weak.lock(); popup && popup -> isRunning()) {
                    auto &open = popup -> m_expanded[static_cast<size_t>(section)];
                    open = !open;
                    popup -> rebuildList();
                }
            });
        };

        auto position = CCPoint{width - 20.f, headerHeight / 2.f};

        if (auto arrow = GeodeSquareSprite::createWithSpriteFrameName("navArrowBtn_001.png")) {
            arrow -> getTopSprite() -> setRotation(expanded ? 270.f : 90.f);
            control(row, arrow, position, {18.f, 18.f}, id, toggle, true);
        } else {
            textButton(row, expanded ? "-" : "+", position, {18.f, 18.f}, GeodeButtonSprite::Default, id, toggle, true);
        }
    }

    void DualIconTools::addCopyRows(float &top) {
        auto to = m_copySource == KitSlot::P1 ? KitSlot::P2 : KitSlot::P1;
        auto hint = fmt::format("{} is active. Copy goes to {}. Select the {} preview to reverse.", playerName(m_copySource), playerName(to), playerName(to));
        auto hintRow = addRow(top, copyHintHeight, 65);
        auto hintLabel = label(hintRow, hint.c_str(), {14.f, copyHintHeight / 2.f}, 0.33f, true);

        hintLabel -> setColor(secondaryText());
        hintLabel -> limitLabelWidth(hintRow -> getContentWidth() - 24.f, 0.33f, 0.27f);

        for (size_t i = m_copySource == KitSlot::P1 ? 1 : 0; i < categoryNames.size(); ++i) {
            auto row = addRow(top, copyRowHeight, i % 2 == 0 ? 30 : 65);
            auto width = row -> getContentWidth();
            auto title = label(row, categoryNames[i], {14.f, 21.f}, 0.36f, true);

            title -> limitLabelWidth(width - 112.f, 0.36f, 0.25f);

            auto detail = label(row, copyContents[i], {14.f, 9.f}, 0.26f, true);

            detail -> setColor(secondaryText());
            detail -> limitLabelWidth(width - 112.f, 0.26f, 0.20f);

            auto category = static_cast<kits::Category>(i);
            auto id = fmt::format("copy-category-{}", i);

            actionButton(row, "Copy", nullptr, {width - 48.f, copyRowHeight / 2.f}, optionButtonSize, GeodeButtonSprite::Default, id.c_str(), [this, category](auto) { requestCopy(m_copySource, category); }, true);
        }
    }

    CCSprite *DualIconTools::checkSprite(bool linked) {
        return CCSprite::createWithSpriteFrameName(linked ? "GJ_checkOn_001.png" : "GJ_checkOff_001.png");
    }

    namespace {
        bool fullKitLinked() {
            auto values = sdi::kits::kitLinks();
            return values == sdi::kits::fullKitLinks(true);
        }
    }

    void DualIconTools::refreshLinks() {
        if (m_fullLinkCheck) {
            if (auto face = checkSprite(fullKitLinked())) {
                limitNodeSize(face, {23.f, 23.f}, 1.f, 0.f);
                m_fullLinkCheck -> setDisplayNode(face);
            }
        }

        for (size_t i = 0; i < m_checks.size(); ++i) {
            if (!m_checks[i]) {
                continue;
            }

            auto linked = sdi::kits::isLinked(static_cast<kits::Link>(i));

            if (auto face = checkSprite(linked)) {
                limitNodeSize(face, {23.f, 23.f}, 1.f, 0.f);
                m_checks[i] -> setDisplayNode(face);
            }
        }
    }

    void DualIconTools::addSyncRows(float &top) {
        for (size_t i = 0; i < linkNames.size(); ++i) {
            auto row = addRow(top, linkRowHeight, i % 2 == 0 ? 30 : 65);
            auto width = row -> getContentWidth();
            auto link = static_cast<kits::Link>(i);
            auto name = label(row, linkNames[i], {14.f, linkRowHeight / 2.f}, 0.36f, true);

            name -> limitLabelWidth(width - 85.f, 0.36f, 0.25f);

            auto infoID = fmt::format("sync-info-{}", i);

            infoButton(row, {width - 48.f, linkRowHeight / 2.f}, infoID.c_str(), linkNames[i], linkDescriptions[i]);

            auto id = fmt::format("sync-{}", i);

            m_checks[i] = control(row, checkSprite(sdi::kits::isLinked(link)), {width - 21.f, linkRowHeight / 2.f}, {23.f, 23.f}, id.c_str(), [link](auto) { sdi::kits::setLink(link, !sdi::kits::isLinked(link)); }, true);
        }

        auto row = addRow(top, 25.f, 55);
        auto hint = label(row, "Inversion swaps the source of linked colors.", {14.f, 12.5f}, 0.30f, true);

        hint -> setColor(secondaryText());
        hint -> limitLabelWidth(row -> getContentWidth() - 28.f, 0.30f, 0.20f);
    }

    void DualIconTools::addDangerRows(float &top) {
        auto fill = captionFill();
        auto caption = addRow(top, captionHeight, fill.a);

        caption -> setColor({fill.r, fill.g, fill.b});

        label(caption, "DANGER ZONE", {13.f, captionHeight / 2.f}, 0.32f, true) -> setColor(dangerHeadingColor);

        auto centerY = dangerRowHeight / 2.f;
        auto copy = addRow(top, dangerRowHeight, 65);
        auto width = copy -> getContentWidth();
        auto source = m_copySource;
        auto fromP1 = source == KitSlot::P1;
        auto title = fromP1 ? "Copy Entire P1 Kit to P2" : "Copy Entire P2 Kit to P1";
        auto copyTitle = label(copy, title, {14.f, centerY}, 0.35f, true);

        copyTitle -> limitLabelWidth(width - 130.f, 0.35f, 0.24f);

        infoButton(copy, {width - 94.f, centerY}, "copy-entire-kit-info", title, fromP1 ? "Replaces P2's saved icons in all nine modes, colors, glow and effects with P1's. Turns off P2 links so you can edit P2 separately afterwards. You will be asked to confirm." : "Replaces P1's saved icons in all nine modes, colors, glow and effects with P2's saved values. P2's active links stay enabled. You will be asked to confirm.");

        actionButton(copy, "Copy", nullptr, {width - 48.f, centerY}, optionButtonSize, GeodeButtonSprite::Delete,
            "copy-entire-p1-kit", [source](auto) { requestCopy(source, kits::Category::All); }, true);

        top -= dangerRowGap;

        auto link = addRow(top, dangerRowHeight, 30);
        auto linkTitle = label(link, "Link Entire Kit", {14.f, centerY}, 0.35f, true);

        linkTitle -> limitLabelWidth(width - 85.f, 0.35f, 0.24f);

        infoButton(link, {width - 48.f, centerY}, "sync-all-info", "Link Entire Kit",
            "P2 follows P1's icons in all nine modes, colors, glow and effects while enabled. P2's own choices stay saved and return when you turn this off.");

        m_fullLinkCheck = control(link, checkSprite(fullKitLinked()), {width - 21.f, centerY},
            {23.f, 23.f}, "sync-all", [](auto) { sdi::kits::setFullLink(!fullKitLinked()); }, true);

        top -= dangerRowGap;

        auto reset = addRow(top, dangerRowHeight, 20);
        auto description = label(reset, "Reset P2 Kit", {14.f, centerY}, 0.36f, true);

        description -> limitLabelWidth(width - 130.f, 0.36f, 0.25f);

        constexpr auto resetHelp = "Restore P2's saved icons, colors, glow and effects to their defaults. This also turns off all P2 links and color inversion. You will be asked to confirm.";

        infoButton(reset, {width - 94.f, centerY}, "reset-info", "Reset P2 Kit", resetHelp);

        actionButton(reset, "Reset", nullptr, {width - 48.f, centerY}, optionButtonSize, GeodeButtonSprite::Delete, "reset-p2", [](auto) {
            requestReset();
        }, true);
    }

    void DualIconTools::rebuildList() {
        auto offset = m_list -> getScrollFromTop();
        auto dangerOffset = offset - m_dangerOffset;
        bool keepDangerPosition = m_rows && dangerOffset >= 0.f;

        m_list -> m_scrollDecay = 0.f;
        m_list -> m_scrolling = false;
        m_list -> unschedule(schedule_selector(CCScrollLayerExt::updateScrollDecay));

        auto categories = categoryNames.size() - (m_copySource == KitSlot::P1 ? 1 : 0);
        auto copyHeight = m_expanded[static_cast<size_t>(Section::Copy)] ? copyHintHeight + copyRowHeight * categories : 0.f;
        auto syncHeight = m_expanded[static_cast<size_t>(Section::Sync)] ? linkRowHeight * linkNames.size() + 25.f : 0.f;
        auto managementHeight = 2.f * headerHeight + copyHeight + syncHeight;
        auto dangerHeight = 3.f * dangerRowHeight + 2.f * dangerRowGap;

        // The inline red title can move fully through the header even when
        // all Danger Zone actions fit below it.
        auto height = managementHeight + captionHeight + std::max(viewportHeight, dangerHeight);

        const auto width = m_list -> getContentWidth();

        auto content = m_list -> m_contentLayer;

        content -> stopAllActions();

        m_checks.fill(nullptr);
        m_fullLinkCheck = nullptr;

        content -> removeAllChildrenWithCleanup(true);
        content -> setContentSize({width, height});

        // Keep rows together so GenericContentLayer does not cull each row while scrolling.
        m_rows = CCNode::create();
        m_rows -> setAnchorPoint({0.f, 0.f});
        m_rows -> setContentSize(content -> getContentSize());

        content -> addChild(m_rows);

        auto top = content -> getContentHeight();
        auto to = m_copySource == KitSlot::P1 ? KitSlot::P2 : KitSlot::P1;
        auto copyTitle = fmt::format("Copy {} to {}", playerName(m_copySource), playerName(to));

        addSection(top, Section::Copy, copyTitle.c_str(), "copy-active-kit");

        if (m_expanded[static_cast<size_t>(Section::Copy)]) {
            addCopyRows(top);
        }

        addSection(top, Section::Sync, "Shared Appearance", "synchronization");

        if (m_expanded[static_cast<size_t>(Section::Sync)]) {
            addSyncRows(top);
        }

        m_dangerOffset = content -> getContentHeight() - top;
        addDangerRows(top);

        if (keepDangerPosition) {
            offset = m_dangerOffset + dangerOffset;
        }
        m_scrollbar -> setVisible(height > viewportHeight);
        m_list -> scrollToFromTop(std::clamp(offset, 0.f, std::max(0.f, height - viewportHeight)));

        // Recalculate child visibility after the content layer is resized and positioned.
        content -> setPosition(content -> getPosition());
        updatePinnedTitle(0.f);
    }
}
