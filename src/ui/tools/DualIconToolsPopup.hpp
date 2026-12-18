#pragma once
#include "../DualIconTools.hpp"
#include "KitActions.hpp"
#include "PopupControls.hpp"
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/Scrollbar.hpp>

namespace sdi::ui::tools {

    inline constexpr std::array linkNames{"Icons", "Primary Color", "Secondary Color", "Glow", "Effects", "Invert Linked Colors"};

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
        static constexpr CCSize optionButtonSize {68.f, 23.f};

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
        sdi::kits::KitHistory *m_history = nullptr;

        SimplePlayer *m_p1 = nullptr;
        SimplePlayer *m_p2 = nullptr;

        std::array<CCLabelBMFont *, 2> m_previewHeadings{};

        Button *m_undo = nullptr;
        ScrollLayer *m_list = nullptr;
        CCNode *m_rows = nullptr;
        Scrollbar *m_scrollbar = nullptr;
        IconType m_p2Mode = IconType::Cube;
        KitSlot m_copySource = KitSlot::P1;

        std::array<Button *, linkNames.size()> m_checks{};
        std::array<bool, 2> m_expanded{false, false};

        geode::comm::ListenerHandle m_listener;

        IconType modeFor(KitSlot slot) const;

        void selectPreview(KitSlot slot);

        void updatePreview(SimplePlayer *preview, KitSlot slot, IconType mode);

        void refreshKits();

        SimplePlayer *addPreview(CCNode *strip, float x, KitSlot slot);

        void addUndo();

        CCLayerColor *addRow(float &top, float height, unsigned char shade);

        void infoButton(CCNode *parent, CCPoint position, char const *id, char const *title, char const *description);

        void addSection(float &top, Section section, char const *title, char const *id, ccColor3B titleColor = {255, 255, 255}, unsigned char shade = 42);

        void addCopyRows(float &top);

        static CCSprite *checkSprite(bool linked);

        void refreshLinks();

        void addSyncRows(float &top);

        void rebuildList();

        bool init(GJGarageLayer *garage, sdi::kits::KitHistory &history, IconType p2Mode, sdi::ui::SelectGaragePreview selectPreview);

    public:
        static DualIconTools *create(GJGarageLayer *garage, sdi::kits::KitHistory &history, IconType p2Mode, sdi::ui::SelectGaragePreview selectPreview);
    };
}
