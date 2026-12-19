#include "DualIconToolsPopup.hpp"
#include "../components/IconPreview.hpp"
#include "../../compatibility/MoreIcons.hpp"
#include <algorithm>

namespace sdi::ui::tools {
    IconType DualIconTools::modeFor(KitSlot slot) const {
        return sdi::kits::garagePreviewMode(slot);
    }

    void DualIconTools::selectPreview(KitSlot slot) {
        auto mode = modeFor(slot);
        bool sourceChanged = slot != m_copySource;

        m_copySource = slot;

        m_selectPreview(slot, mode);
        refreshKits();

        if (sourceChanged) {
            rebuildList();
        }
    }

    void DualIconTools::updatePreview(SimplePlayer *preview, KitSlot slot, IconType mode) {
        auto kit = sdi::kits::loadEffective(slot);
        auto frame = sdi::kits::frame(mode);

        preview -> updatePlayerFrame(kit.*frame, mode);
        sdi::compatibility::renderCustomIcon(preview, mode, sdi::kits::customIcon(slot, mode, true));

        sdi::ui::applyPalette(preview, sdi::kits::resolvePalette(slot, mode));

        auto center = preview -> getParent() -> getContentSize() / 2.f + CCPoint{0.f, -9.f};
        auto scale = 0.86f;

        if (auto layer = preview -> m_firstLayer; layer && layer -> isVisible()) {
            auto bounds = layer -> boundingBox();

            if (bounds.size.width > 0.f && bounds.size.height > 0.f) {
                scale = std::min({scale, 42.f / bounds.size.width, 29.f / bounds.size.height});
                center -= CCPoint{bounds.getMidX(), bounds.getMidY()} * scale;
            }
        }

        preview -> setScale(scale);
        preview -> setPosition(center);
    }

    void DualIconTools::refreshKits() {
        updatePreview(m_p1, KitSlot::P1, modeFor(KitSlot::P1));
        updatePreview(m_p2, KitSlot::P2, modeFor(KitSlot::P2));

        for (size_t i = 0; i < m_previewHeadings.size(); ++i) {
            auto slot = static_cast<KitSlot>(i);

            bool active = slot == m_copySource;

            auto heading = m_previewHeadings[i];
            auto title = active ? fmt::format("{}  Active", playerName(slot)) : std::string(playerName(slot));

            heading -> setString(title.c_str());
            heading -> setColor(active ? headingColor : secondaryText());
        }

        if (m_undo) {
            auto enabled = !m_history -> empty();

            m_undo -> setEnabled(enabled);
            m_undo -> setOpacity(enabled ? 255 : 110);
        }
    }

    SimplePlayer *DualIconTools::addPreview(CCNode *strip, float x, KitSlot slot) {
        auto card = CCNode::create();
        float width = std::min(124.f, strip -> getContentWidth() / 2.f - 42.f);

        card -> setContentSize({width, 58.f});
        card -> setAnchorPoint({.5f, .5f});

        auto heading = label(card, playerName(slot), {width / 2.f, 46.f}, 0.38f);

        m_previewHeadings[static_cast<size_t>(slot)] = heading;

        auto preview = SimplePlayer::create(1);

        if (!preview) {
            return nullptr;
        }

        preview -> setID(slot == KitSlot::P1 ? "tools-p1-icon"_spr : "tools-p2-icon"_spr);
        card -> addChild(preview);

        auto button = control(strip, card, {x, 29.f}, {width, 58.f}, slot == KitSlot::P1 ? "select-p1-preview" : "select-p2-preview", [this, slot](auto) { selectPreview(slot); });

        return button ? preview : nullptr;
    }
}
