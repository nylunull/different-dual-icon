#pragma once
#include "../DualIconTools.hpp"
#include "KitActions.hpp"
#include "PopupControls.hpp"
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/Scrollbar.hpp>

namespace sdi::ui::tools {

    inline constexpr std::array linkNames{"All Icon Modes", "Primary Color", "Secondary Color", "Glow", "Effects", "Invert Linked Colors"};

    constexpr std::array linkDescriptions {
        "Use P1's icons for every mode on P2. Turn this off to restore P2's saved icons.",
        "Use P1's primary color on P2. Turn this off to restore P2's saved primary color.",
        "Use P1's secondary color on P2. Turn this off to restore P2's saved secondary color.",
        "Use P1's glow color and glow toggle on P2. Turn this off to restore P2's saved glow.",
        "Use P1's trail, ship fire, death effect and explosion toggle on P2. Turn this off to restore P2's saved effects.",
        "Linked P2 colors use the opposite P1 channel. Link both colors to invert both. Turning this off restores the "
        "normal source."
    };

    class DualIconTools : public ToolsPopup {
        static constexpr ccColor3B headingColor {255, 210, 92};
        static constexpr ccColor3B dangerHeadingColor {255, 133, 110};
        static constexpr CCSize optionButtonSize {68.f, 23.f};

        enum class Section {
            Copy,
            Sync
        };

        static constexpr float viewportHeight = 132.f;
        static constexpr float captionHeight = 20.f;
        static constexpr float headerHeight = 23.f;
        static constexpr float copyRowHeight = 32.f;
        static constexpr float copyHintHeight = 25.f;
        static constexpr float linkRowHeight = 29.f;
        static constexpr float dangerRowHeight = 31.f;
        static constexpr float dangerRowGap = 5.f;

        Ref<GJGarageLayer> m_garage;

        sdi::ui::SelectGaragePreview m_selectPreview;
        sdi::kits::KitHistory *m_history = nullptr;

        SimplePlayer *m_p1 = nullptr;
        SimplePlayer *m_p2 = nullptr;

        std::array<CCLabelBMFont *, 2> m_previewHeadings{};

        Button *m_undo = nullptr;

        ScrollLayer *m_list = nullptr;

        CCLabelBMFont *m_managementTitle = nullptr;
        CCLabelBMFont *m_dangerTitle = nullptr;

        float m_dangerOffset = 0.f;

        CCNode *m_rows = nullptr;

        Scrollbar *m_scrollbar = nullptr;

        KitSlot m_copySource = KitSlot::P1;

        std::array<Button *, linkNames.size()> m_checks{};
        Button *m_fullLinkCheck = nullptr;
        std::array<bool, 2> m_expanded{false, false};

        geode::comm::ListenerHandle m_listener;

        IconType modeFor(KitSlot slot) const;

        void selectPreview(KitSlot slot);

        void updatePreview(SimplePlayer *preview, KitSlot slot, IconType mode);

        void refreshKits();

        SimplePlayer *addPreview(CCNode *strip, float x, KitSlot slot);

        void addUndo();

        CCLayerColor *addRow(float &top, float height, unsigned char shade);

        ccColor4B captionFill() const;

        void updatePinnedTitle(float);

        void infoButton(CCNode *parent, CCPoint position, char const *id, char const *title, char const *description);

        void addSection(float &top, Section section, char const *title, char const *id, ccColor3B titleColor = {255, 255, 255}, unsigned char shade = 42);

        void addCopyRows(float &top);

        static CCSprite *checkSprite(bool linked);

        void refreshLinks();

        void addSyncRows(float &top);

        void addDangerRows(float &top);

        void rebuildList();

        bool init(GJGarageLayer *garage, sdi::kits::KitHistory &history, sdi::ui::SelectGaragePreview selectPreview);

    public:
        static DualIconTools *create(GJGarageLayer *garage, sdi::kits::KitHistory &history, sdi::ui::SelectGaragePreview selectPreview);
    };
}
