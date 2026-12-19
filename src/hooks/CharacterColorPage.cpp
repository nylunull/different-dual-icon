#include "../compatibility/Appearance.hpp"
#include "../core/KitStorage.hpp"
#include "../ui/DualIconTools.hpp"
#include <Geode/Geode.hpp>
#include <Geode/modify/CharacterColorPage.hpp>
#include <array>
#include "../ui/colors/PaletteEditor.hpp"
#include "../ui/colors/SelectionCorners.hpp"
#include "../ui/colors/VehicleSelector.hpp"
#include "../ui/components/IconPreview.hpp"
#include <algorithm>

using namespace geode::prelude;
using namespace sdi::ui::colors;

using sdi::ui::applyPalette;
using sdi::ui::SelectionCorners;

#ifdef GEODE_IS_DESKTOP
using sdi::ui::VehicleMouseTarget;
#endif

namespace {
    constexpr auto paletteModeKey = "color-picker-mode-v1";
    constexpr auto lastModeBeforeGeneralKey = "color-picker-last-mode-v1";
    constexpr int generalPalette = -1;

    std::optional<IconType> savedPaletteMode(char const *key) {
        auto savedMode = Mod::get() -> getSavedValue<int>(key, static_cast<int>(IconType::Cube));

        if (savedMode == generalPalette) {
            return std::nullopt;
        }

        if (savedMode >= 0 && savedMode < static_cast<int>(sdi::modeKeys.size())) {
            return static_cast<IconType>(savedMode);
        }

        return IconType::Cube;
    }

    void centerCursor(CCNode *cursor, CCNode *swatch) {
        if (!cursor || !cursor -> getParent() || !swatch) {
            return;
        }

        auto worldCenter = swatch -> convertToWorldSpace(swatch -> getContentSize() / 2.f);

        cursor -> setPosition(cursor -> getParent() -> convertToNodeSpace(worldCenter));
    }

    constexpr std::array iconTypes{
        IconType::Cube, IconType::Ship,  IconType::Ball,   IconType::Ufo,
        IconType::Wave, IconType::Robot, IconType::Spider, IconType::Swing,
    };

}

class $modify(MyCharacterColorPage, CharacterColorPage) {
    static constexpr std::array colorLinks{
        sdi::kits::Link::Primary,
        sdi::kits::Link::Secondary,
        sdi::kits::Link::Glow,
    };

    struct Fields {
        bool ready = false;

        std::optional<IconType> mode;

        IconType vehicle = IconType::Ship;

        std::optional<sdi::KitSlot> player;

        CCNode *editor = nullptr;

        std::array<Button *, 2> playerButtons{};
        std::array<CCLabelBMFont *, 2> playerLabels{};
        std::array<Button *, 8> previewButtons{};

        SelectionCorners *selection = nullptr;

        Button *general = nullptr;
        CCLabelBMFont *generalLabel = nullptr;
        CCSize selectionSize{};
        Ref<CCLabelBMFont> m_pLabel;

        std::array<CCMenuItemSpriteExtra *, 3> linkButtons{};
        geode::comm::ListenerHandle linkListener;
    };

    static void onModify(auto &self) {
        (void)self.setHookPriority("CharacterColorPage::onPlayerColor", Priority::Replace);
        (void)self.setHookPriority("CharacterColorPage::toggleGlow", Priority::Replace);
    }

    sdi::KitSlot activeSlot() {
        if (m_fields -> player) {
            return *m_fields -> player;
        }

        return Mod::get() -> getSavedValue<bool>("2pselected", false) ? sdi::KitSlot::P2 : sdi::KitSlot::P1;
    }

    bool editingMode() {
        return m_fields -> ready && sdi::kits::modeColorsEnabled() && m_fields -> mode.has_value();
    }

    bool linked(sdi::kits::Link channel) {
        return activeSlot() == sdi::KitSlot::P2 && sdi::kits::isLinked(channel);
    }

    std::optional<IconType> scopeMode() {
        if (!editingMode()) {
            return std::nullopt;
        }

        return m_fields -> mode;
    }

    template <class Edit> void editMode(Edit change) {
        if (!editingMode()) {
            return;
        }

        auto slot = activeSlot();
        auto palettes = sdi::kits::modePalettes(slot);
        auto &palette = palettes[*sdi::kits::modeIndex(*m_fields -> mode)];
        auto updated = palette;

        change(updated);

        if (updated == palette) {
            return;
        }

        palette = updated;

        sdi::kits::saveModePalettes(slot, palettes);
        sdi::kits::AppearanceChanged{}.send();
    }

    void selectMode(std::optional<IconType> mode) {
        m_fields -> mode = mode;
        Mod::get() -> setSavedValue<int>(paletteModeKey, mode ? static_cast<int>(*mode) : generalPalette);

        if ((mode == IconType::Ship || mode == IconType::Jetpack) && m_fields -> vehicle != *mode) {
            m_fields -> vehicle = *mode;

            if (auto preview = nativePreview(1)) {
                auto kit = sdi::kits::loadEffective(activeSlot());
                preview -> updatePlayerFrame(kit.*sdi::kits::frame(*mode), *mode);
            }
        }

        refreshPaletteEditor();
    }

    void toggleGeneral() {
        if (auto mode = m_fields -> mode) {
            Mod::get() -> setSavedValue<int>(lastModeBeforeGeneralKey, static_cast<int>(*mode));
            selectMode(std::nullopt);

            return;
        }

        selectMode(savedPaletteMode(lastModeBeforeGeneralKey).value_or(IconType::Cube));
    }

    void switchVehicle() {
        selectMode(m_fields -> vehicle == IconType::Ship ? IconType::Jetpack : IconType::Ship);
    }

    SimplePlayer *nativePreview(size_t index) {
        if (!m_playerObjects || index >= m_playerObjects -> count()) {
            return nullptr;
        }

        return typeinfo_cast<SimplePlayer *>(m_playerObjects -> objectAtIndex(index));
    }

    IconType previewMode(size_t index) {
        return index == 1 ? m_fields -> vehicle : iconTypes[index];
    }

    void reloadPreviewFrames() {
        auto kit = sdi::kits::loadEffective(activeSlot());

        for (size_t i = 0; i < iconTypes.size(); ++i) {
            if (auto icon = nativePreview(i)) {
                auto type = previewMode(i);
                icon -> updatePlayerFrame(kit.*sdi::kits::frame(type), type);
            }
        }
    }

    void selectPlayer(sdi::KitSlot player) {
        if (activeSlot() == player) {
            return;
        }

        m_fields -> player = player;
        reloadPreviewFrames();
        refreshPaletteEditor();
    }

    CCPoint previewCenter(SimplePlayer *icon) {
        return m_mainLayer -> convertToNodeSpace(icon -> convertToWorldSpace(icon -> getContentSize() / 2.f));
    }

    void addPaletteControls() {
        auto cube = nativePreview(0);
        auto ship = nativePreview(1);
        auto primary = m_modeButtons && m_modeButtons -> count() ? typeinfo_cast<CCNode *>(m_modeButtons -> objectAtIndex(0)) : nullptr;

        if (!m_mainLayer || !cube || !ship || !primary) {
            return;
        }

        auto editor = CCNode::create();
        editor -> setID("native-palette-editor"_spr);
        m_fields -> editor = editor;
        m_mainLayer -> addChild(editor, 15);

        auto first = previewCenter(cube);
        float step = previewCenter(ship).x - first.x;
        float cellWidth = std::clamp(step * .94f, 24.f, 49.f);

        m_fields -> selectionSize = CCSize{cellWidth, 44.f};
        for (size_t i = 0; i < iconTypes.size(); ++i) {
            auto icon = nativePreview(i);

            if (!icon) {
                continue;
            }

            CCNode *hitbox = nullptr;
#ifdef GEODE_IS_DESKTOP
            if (i == 1) {
                hitbox = VehicleMouseTarget::create([this] { switchVehicle(); });
            }
#endif
            if (!hitbox) {
                hitbox = CCNode::create();
            }
            hitbox -> setContentSize(m_fields -> selectionSize);
            auto item = Button::createWithNode(hitbox, [this, i](auto) {
#ifdef GEODE_IS_MOBILE
                if (i == 1 && scopeMode() == previewMode(i)) {
                    switchVehicle();

                    return;
                }
#endif
                selectMode(previewMode(i));
            });
            item -> setPosition(previewCenter(icon));
            item -> setTouchPriority(-515);
            item -> setID(fmt::format("{}/palette-preview-{}", Mod::get() -> getID(), i));
            editor -> addChild(item);
            m_fields -> previewButtons[i] = item;
        }
        auto outline = SelectionCorners::create(m_fields -> selectionSize);

        if (outline) {
            outline -> setID("palette-selection-outline"_spr);
            editor -> addChild(outline, 1);
        }
        m_fields -> selection = outline;

        auto edge = m_mainLayer -> convertToNodeSpace(primary -> convertToWorldSpace({0.f, primary -> getContentHeight() / 2.f}));

        auto toolbar = CCNode::create();

        toolbar -> setID("palette-toolbar"_spr);

        float start = first.x - cellWidth / 2.f + 18.f;

        toolbar -> setPosition({start, edge.y});
        toolbar -> setScale(std::clamp((edge.x - start - 8.f) / 123.f, .62f, 1.f));

        editor -> addChild(toolbar);

        auto track = chip({65.f, 22.f}, {57, 57, 61});

        if (track) {
            track -> setPosition({32.5f, 0.f});
            toolbar -> addChild(track);
        }

        for (size_t i = 0; i < 2; ++i) {
            auto slot = i == 0 ? sdi::KitSlot::P1 : sdi::KitSlot::P2;
            auto button = textButton(toolbar, {17.f + static_cast<float>(i) * 31.f, 0.f}, {29.f, 18.f}, i == 0 ? "P1" : "P2", [this, slot](auto) { selectPlayer(slot); }, &m_fields -> playerLabels[i]);

            if (button) {
                button -> setID(i == 0 ? "palette-player-1"_spr : "palette-player-2"_spr);
            }

            m_fields -> playerButtons[i] = button;
        }

        auto generalTrack = chip({54.f, 22.f}, {57, 57, 61});

        if (generalTrack) {
            generalTrack -> setPosition({96.f, 0.f});
            toolbar -> addChild(generalTrack);
        }

        m_fields -> general = textButton(toolbar, {96.f, 0.f}, {50.f, 18.f}, "General", [this](auto) { toggleGeneral(); }, &m_fields -> generalLabel);

        if (m_fields -> general) {
            m_fields -> general -> setID("palette-general"_spr);
        }
    }

    void refreshPaletteEditor() {
        if (!m_fields -> ready) {
            return;
        }

        bool enabled = sdi::kits::modeColorsEnabled();

        if (enabled && !m_fields -> editor) {
            addPaletteControls();
        }

        if (m_fields -> editor) {
            m_fields -> editor -> setVisible(enabled);

            for (size_t i = 0; i < m_fields -> playerButtons.size(); ++i) {
                bool selected = i == static_cast<size_t>(activeSlot());
                styleSegment(m_fields -> playerButtons[i], m_fields -> playerLabels[i], selected);
            }

            auto scope = scopeMode();

            bool showSelection = false;

            for (size_t i = 0; scope && m_fields -> selection && i < iconTypes.size(); ++i) {
                if (*scope == previewMode(i) && m_fields -> previewButtons[i]) {
                    m_fields -> selection -> setMode(*scope);
                    m_fields -> selection -> setPosition(m_fields -> previewButtons[i] -> getPosition());
                    showSelection = true;
                    break;
                }
            }

            if (m_fields -> selection) {
                m_fields -> selection -> setActive(showSelection);
            }

            styleSegment(m_fields -> general, m_fields -> generalLabel, !scope);
        }

        if (m_fields -> m_pLabel) {
            m_fields -> m_pLabel -> setVisible(!enabled);
        }

        auto palette = sdi::kits::resolvePalette(activeSlot(), scopeMode());

        if (m_glowToggler) {
            m_glowToggler -> toggle(!palette.glow);
        }

        toggleGlowItems(palette.glow);
        updateColorMode(m_colorMode);
        updateIconColors();
    }

    CCNode *colorCursor(int index) {
        if (!m_cursors || index < 0 || static_cast<unsigned>(index) >= m_cursors -> count()) {
            return nullptr;
        }

        return typeinfo_cast<CCNode *>(m_cursors -> objectAtIndex(index));
    }

    void refreshLinks() {
        if (m_glowToggler) {
            m_glowToggler -> setEnabled(!linked(sdi::kits::Link::Glow));
        }

        for (size_t i = 0; i < colorLinks.size(); ++i) {
            auto link = m_fields -> linkButtons[i];

            if (!link) {
                continue;
            }

            auto mode = m_modeButtons && i < m_modeButtons -> count() ? typeinfo_cast<CCNode *>(m_modeButtons -> objectAtIndex(i)) : nullptr;
            link -> setVisible(mode && mode -> isVisible() && linked(colorLinks[i]));

            if (auto menu = link -> getParent(); mode && menu) {
                auto position = mode -> convertToWorldSpaceAR({12.f, 12.f});
                link -> setPosition(menu -> convertToNodeSpace(position));
            }
        }
    }

    void unlinkColor(CCObject *sender) {
        auto button = typeinfo_cast<CCNode *>(sender);
        if (!button || button -> getTag() < 0 || static_cast<size_t>(button -> getTag()) >= colorLinks.size()) {
            return;
        }

        sdi::kits::setLink(colorLinks[button -> getTag()], false);
    }

    bool init() {
        if (!CharacterColorPage::init()) {
            return false;
        }

        m_fields -> player = activeSlot();

        bool secondPlayer = activeSlot() == sdi::KitSlot::P2;

        m_fields -> mode = savedPaletteMode(paletteModeKey);

        bool restoreVehicle = sdi::kits::modeColorsEnabled() && (m_fields -> mode == IconType::Ship || m_fields -> mode == IconType::Jetpack);

        if (restoreVehicle) {
            m_fields -> vehicle = *m_fields -> mode;
        }

        if (secondPlayer || restoreVehicle) {
            reloadPreviewFrames();
            updateIconColors();
        }

        if (auto cursor = colorCursor(0)) {
            auto label = CCLabelBMFont::create(secondPlayer ? "P2" : "P1", "bigFont.fnt");

            m_fields -> m_pLabel = label;

            label -> setScale(0.3f);
            label -> setAnchorPoint({secondPlayer ? 1.f : 0.f, 1.f});
            label -> setColor(secondPlayer ? ccc3(0, 255, 255) : ccc3(255, 255, 0));
            label -> setID("player-label"_spr);

            cursor -> addChild(label);

            label -> setPosition({secondPlayer ? cursor -> getContentWidth() - 2.5f : 2.5f, cursor -> getContentHeight() - 1.f});
        }

        if (m_modeButtons && m_buttonMenu) {
            for (unsigned i = 0; i < colorLinks.size() && i < m_modeButtons -> count(); ++i) {
                auto sprite = sdi::ui::linkSprite(13.f);

                if (!sprite) {
                    continue;
                }
                auto link = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(MyCharacterColorPage::unlinkColor));

                link -> setID(fmt::format("{}/unlink-color-{}", Mod::get() -> getID(), i));
                link -> setTag(i);

                m_buttonMenu -> addChild(link, 10);
                m_fields -> linkButtons[i] = link;
            }
            refreshLinks();
        }

        m_fields -> ready = true;

        if (secondPlayer || sdi::kits::modeColorsEnabled()) {
            refreshPaletteEditor();
        }
        m_fields -> linkListener = sdi::kits::AppearanceChanged{}.listen([this] {
            if (isRunning()) {
                refreshPaletteEditor();
            }
        });

        return true;
    }

    void toggleShip(CCObject *sender) {
        CharacterColorPage::toggleShip(sender);

        if (sender) {
            m_fields -> vehicle = sender -> getTag() == 8 ? IconType::Jetpack : IconType::Ship;
        }

        if (m_fields -> ready && (activeSlot() == sdi::KitSlot::P2 || sdi::kits::modeColorsEnabled())) {
            reloadPreviewFrames();

            if (scopeMode() == IconType::Ship || scopeMode() == IconType::Jetpack) {
                selectMode(m_fields -> vehicle);

                return;
            }
            refreshPaletteEditor();
        }
    }

    void updateColorMode(int p0) {
        CharacterColorPage::updateColorMode(p0);
        refreshLinks();

        if (auto cursor = colorCursor(p0); cursor && m_fields -> m_pLabel) {
            m_fields -> m_pLabel -> removeFromParentAndCleanup(false);
            cursor -> addChild(m_fields -> m_pLabel.data());
        }

        if ((activeSlot() == sdi::KitSlot::P2 || editingMode()) && m_colorButtons) {
            auto palette = sdi::kits::resolvePalette(activeSlot(), scopeMode());

            const std::array indices{palette.primary, palette.secondary, palette.glowColor};

            for (auto [id, sprite] : CCDictionaryExt<intptr_t, ColorChannelSprite *>(m_colorButtons)) {
                for (size_t i = 0; i < indices.size(); ++i) {
                    if (id == indices[i] && sprite) {
                        centerCursor(colorCursor(static_cast<int>(i)), sprite);
                    }
                }
            }
        }
    }

    void onPlayerColor(CCObject *sender) {
        if (!sender) {
            return;
        }

        if (activeSlot() == sdi::KitSlot::P2 && m_colorMode >= 0 && m_colorMode <= 2) {
            auto link = colorLinks[m_colorMode];

            if (sdi::kits::isLinked(link)) {
                sdi::ui::showLinkedHint();

                return;
            }
        }

        if (editingMode() && m_colorMode >= 0 && m_colorMode < 3) {
            int value = sender -> getTag();
            auto type = m_colorMode == 0 ? UnlockType::Col1 : UnlockType::Col2;

            if (!GameManager::get() -> isColorUnlocked(value, type)) {
                if (m_delegate) {
                    m_delegate -> showUnlockPopup(value, type);
                }

                return;
            }

            constexpr std::array channels{&sdi::ModePalette::primary, &sdi::ModePalette::secondary,
                                          &sdi::ModePalette::glowColor};
            auto field = channels[m_colorMode];
            editMode([field, value](auto &palette) { palette.*field = value; });
            return;
        }

        UnlockType unlocktype;
        auto GM = GameManager::get();

        switch (m_colorMode) {
            case 0:
                unlocktype = UnlockType::Col1;
                break;
            default:
                unlocktype = UnlockType::Col2;
                break;
        }

        if (m_colorMode >= 0 && m_colorMode <= 2 && activeSlot() == sdi::KitSlot::P2) {
            if (!GM -> isColorUnlocked(sender -> getTag(), unlocktype)) {
                if (m_delegate) {
                    m_delegate -> showUnlockPopup(sender -> getTag(), unlocktype);
                }
                return;
            }

            static constexpr auto fields = {sdi::kits::primary, sdi::kits::secondary, sdi::kits::glowColor};
            auto const &field = fields.begin()[m_colorMode];

            if (sdi::kits::read(sdi::KitSlot::P2, field) != sender -> getTag()) {
                centerCursor(colorCursor(m_colorMode), typeinfo_cast<CCNode *>(sender));
                sdi::kits::write(sdi::KitSlot::P2, field, sender -> getTag());
            } else if (m_delegate) {
                m_delegate -> showUnlockPopup(sender -> getTag(), unlocktype);
            }

            updateIconColors();
        } else {
            CharacterColorPage::onPlayerColor(sender);
        }


        if (sdi::kits::modeColorsEnabled()) {
            sdi::kits::AppearanceChanged{}.send();
        } else {
            sdi::appearance::queueUpdate();
        }
    }

    void toggleGlow(CCObject *sender) {
        if (editingMode()) {
            if (!linked(sdi::kits::Link::Glow)) {
                auto toggle = typeinfo_cast<CCMenuItemToggler *>(sender);

                if (toggle) {
                    editMode([toggle](auto &palette) { palette.glow = toggle -> isOn(); });
                }
            }
            return;
        }

        if (activeSlot() == sdi::KitSlot::P2) {
            if (sdi::kits::isLinked(sdi::kits::Link::Glow)) {
                return;
            }

            sdi::kits::write(sdi::KitSlot::P2, sdi::kits::glow, static_cast<CCMenuItemToggler *>(sender) -> isOn());
            updateIconColors();
        } else {
            CharacterColorPage::toggleGlow(sender);
        }


        if (sdi::kits::modeColorsEnabled()) {
            sdi::kits::AppearanceChanged{}.send();
        } else {
            sdi::appearance::queueUpdate();
        }
    }

    void updateIconColors() {
        CharacterColorPage::updateIconColors();

        auto slot = activeSlot();
        auto selected = scopeMode();

        if (slot == sdi::KitSlot::P2 || selected) {
            for (size_t i = 0; i < iconTypes.size(); ++i) {
                if (auto icon = nativePreview(i)) {
                    auto type = previewMode(i);
                    applyPalette(icon, sdi::kits::resolvePalette(slot, selected ? std::optional{type} : std::nullopt));
                }
            }
        }
    }
};
