#include "Macros.hpp"
#include "../compatibility/Appearance.hpp"
#include "../core/KitStorage.hpp"
#include "../ui/DualIconTools.hpp"
#include <Geode/Geode.hpp>
#include <Geode/modify/CharacterColorPage.hpp>
#include <array>
#include <Geode/ui/NineSlice.hpp>
#include <algorithm>
#include <cmath>
#include <numbers>
#ifdef GEODE_IS_DESKTOP
#include <Geode/cocos/robtop/mouse_dispatcher/CCMouseDispatcher.h>
#endif
using namespace geode::prelude;

namespace {

void applyPalette(SimplePlayer *icon, sdi::Palette palette) {
    auto gm = GameManager::get();
    icon->setColor(gm->colorForIdx(palette.primary));
    icon->setSecondColor(gm->colorForIdx(palette.secondary));
    icon->enableCustomGlowColor(gm->colorForIdx(palette.glowColor));
    icon->m_hasGlowOutline = palette.glow;
    icon->updateColors();
}

void centerCursor(CCNode *cursor, CCNode *swatch) {
    if (!cursor || !cursor->getParent() || !swatch)
        return;
    auto worldCenter = swatch->convertToWorldSpace(swatch->getContentSize() / 2.f);
    cursor->setPosition(cursor->getParent()->convertToNodeSpace(worldCenter));
}

constexpr std::array iconTypes{
    IconType::Cube, IconType::Ship,  IconType::Ball,   IconType::Ufo,
    IconType::Wave, IconType::Robot, IconType::Spider, IconType::Swing,
};

class SelectionCorners final : public CCNode {
  public:
    static SelectionCorners *create(CCSize size) {
        auto corners = new SelectionCorners;
        if (!corners->init()) {
            delete corners;
            return nullptr;
        }
        corners->m_size = size;
        for (auto &segment : corners->m_segments) {
            segment = CCLayerColor::create({255, 255, 255, 255}, 1.f, 1.f);
            segment->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
            corners->addChild(segment);
        }
        corners->updateAppearance(0.f);
        corners->setVisible(false);
        corners->autorelease();
        return corners;
    }

    void setMode(IconType mode) {
        if (m_mode == mode)
            return;
        m_mode = mode;
        updateAppearance(m_expansion);
    }

    void setActive(bool active) {
        if (active == isVisible())
            return;
        setVisible(active);
        if (active) {
            m_elapsed = 0.f;
            updateAppearance(0.f);
            scheduleUpdate();
        } else {
            unscheduleUpdate();
        }
    }

    void update(float delta) override {
        constexpr float openingTime = 1.05f;
        constexpr float closingTime = 1.45f;
        m_elapsed = std::fmod(m_elapsed + delta, openingTime + closingTime);

        bool opening = m_elapsed < openingTime;
        float progress = opening ? m_elapsed / openingTime : (m_elapsed - openingTime) / closingTime;
        float eased = .5f * (1.f - std::cos(std::numbers::pi_v<float> * progress));
        updateAppearance(opening ? eased : 1.f - eased);
    }

  private:
    struct Padding {
        float left, top, right, bottom;
    };

    CCSize m_size;
    IconType m_mode = IconType::Cube;
    std::array<CCLayerColor *, 4> m_segments{};
    float m_elapsed = 0.f;
    float m_expansion = 0.f;

    Padding padding() const {
        switch (m_mode) {
        case IconType::Ufo:
            return {2.f, 3.f, 4.f, 4.f};
        case IconType::Spider:
            return {4.f, 9.f, 3.f, 5.f};
        case IconType::Swing:
            return {3.f, 4.f, 2.f, 1.f};
        default:
            return {};
        }
    }

    void updateAppearance(float expansion) {
        m_expansion = expansion;
        constexpr float maxSpread = 1.45f;
        float spread = maxSpread * expansion;
        float x = m_size.width / 2.f + spread;
        float y = m_size.height / 2.f + spread;
        auto extra = padding();
        float left = -x - extra.left;
        float top = y + extra.top;
        float right = x + extra.right;
        float bottom = -y - extra.bottom;
        constexpr float length = 10.f;
        constexpr float thickness = 1.4f;
        constexpr float minimumOpacity = .65f;
        auto opacity = static_cast<GLubyte>(std::lround(255.f * std::lerp(1.f, minimumOpacity, expansion)));

        // Butt the arms together so the joint has the same opacity as the stroke.
        const std::array positions{
            CCPoint{left, top - thickness},
            CCPoint{left, top - length},
            CCPoint{right - length, bottom},
            CCPoint{right - thickness, bottom + thickness},
        };
        const std::array sizes{
            CCSize{length, thickness},
            CCSize{thickness, length - thickness},
            CCSize{length, thickness},
            CCSize{thickness, length - thickness},
        };
        for (size_t i = 0; i < m_segments.size(); ++i) {
            m_segments[i]->setPosition(positions[i]);
            if (m_segments[i]->getContentSize() != sizes[i])
                m_segments[i]->setContentSize(sizes[i]);
            m_segments[i]->setOpacity(opacity);
        }
    }
};

#ifdef GEODE_IS_DESKTOP
class VehicleMouseTarget final : public CCNode, public CCMouseDelegate {
  public:
    static VehicleMouseTarget *create(geode::Function<void()> onRightClick) {
        auto target = new VehicleMouseTarget;
        if (!target->init()) {
            delete target;
            return nullptr;
        }
        target->m_onRightClick = std::move(onRightClick);
        target->autorelease();
        return target;
    }

    void onEnter() override {
        CCNode::onEnter();
        CCMouseDispatcher::get()->addDelegate(this);
    }

    void onExit() override {
        CCMouseDispatcher::get()->removeDelegate(this);
        CCNode::onExit();
    }

    bool rightClick(float x, float y) override {
        if (!geode::cocos::nodeIsVisible(this))
            return false;
        CCRect bounds{0.f, 0.f, getContentWidth(), getContentHeight()};
        if (!bounds.containsPoint(convertToNodeSpace({x, y})))
            return false;
        m_onRightClick();
        return true;
    }

  private:
    geode::Function<void()> m_onRightClick;
};
#endif

NineSlice *chip(CCSize size, ccColor3B color) {
    auto face = NineSlice::create("square02b_small.png", {}, {5.f, 5.f, 5.f, 5.f});
    face->setContentSize(size);
    face->setColor(color);
    return face;
}

Button *textButton(CCNode *parent, CCPoint pos, CCSize size, const char *title, Button::ButtonCallback callback,
                   CCLabelBMFont **caption = nullptr) {
    auto face = chip(size, {66, 65, 70});
    auto text = CCLabelBMFont::create(title, "bigFont.fnt");
    limitNodeSize(text, {size.width - 6.f, size.height - 4.f}, .38f, 0.f);
    text->setPosition(size / 2.f);
    face->addChild(text);
    if (caption)
        *caption = text;
    auto button = Button::createWithNode(face, std::move(callback));
    button->setPosition(pos);
    button->setTouchPriority(-515);
    parent->addChild(button);
    return button;
}

void styleSegment(Button *button, CCLabelBMFont *caption, bool selected) {
    static_cast<NineSlice *>(button->getDisplayNode())->setColor(selected ? ccc3(97, 96, 103) : ccc3(57, 57, 61));
    caption->setColor(selected ? ccWHITE : ccc3(174, 173, 180));
}
} // namespace

class $modify(MyCharacterColorPage, CharacterColorPage) {
    static constexpr std::array colorLinks{
        sdi::kits::Link::Primary,
        sdi::kits::Link::Secondary,
        sdi::kits::Link::Glow,
    };

    struct Fields {
        bool ready = false;
        int scope = 0;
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
        if (m_fields->player)
            return *m_fields->player;
        return SDI_GET_VALUE(bool, "2pselected", false) ? sdi::KitSlot::P2 : sdi::KitSlot::P1;
    }

    bool editingMode() {
        return m_fields->ready && sdi::kits::modeColorsEnabled() && m_fields->scope != 0;
    }

    bool linked(sdi::kits::Link channel) {
        return activeSlot() == sdi::KitSlot::P2 && sdi::kits::isLinked(channel);
    }

    std::optional<IconType> scopeMode() {
        if (!editingMode())
            return std::nullopt;
        return static_cast<IconType>(m_fields->scope - 1);
    }

    template <class Edit> void editMode(Edit change) {
        if (!editingMode())
            return;
        auto slot = activeSlot();
        auto palettes = sdi::kits::modePalettes(slot);
        auto &palette = palettes[static_cast<size_t>(m_fields->scope - 1)];
        auto updated = palette;
        change(updated);
        if (updated == palette)
            return;
        palette = updated;
        sdi::kits::saveModePalettes(slot, palettes);
        sdi::kits::AppearanceChanged{}.send();
    }

    void selectMode(int index) {
        m_fields->scope = index;
        refreshPaletteEditor();
    }

    void switchVehicle() {
        auto &vehicle = m_fields->vehicle;
        vehicle = vehicle == IconType::Ship ? IconType::Jetpack : IconType::Ship;
        if (auto preview = nativePreview(1)) {
            auto kit = sdi::kits::loadEffective(activeSlot());
            preview->updatePlayerFrame(kit.*sdi::kits::frame(vehicle), vehicle);
        }
        selectMode(static_cast<int>(vehicle) + 1);
    }

    SimplePlayer *nativePreview(size_t index) {
        if (!m_playerObjects || index >= m_playerObjects->count())
            return nullptr;
        return typeinfo_cast<SimplePlayer *>(m_playerObjects->objectAtIndex(index));
    }

    IconType previewMode(size_t index) {
        return index == 1 ? m_fields->vehicle : iconTypes[index];
    }

    void reloadPreviewFrames() {
        auto kit = sdi::kits::loadEffective(activeSlot());
        for (size_t i = 0; i < iconTypes.size(); ++i) {
            if (auto icon = nativePreview(i)) {
                auto type = previewMode(i);
                icon->updatePlayerFrame(kit.*sdi::kits::frame(type), type);
            }
        }
    }

    void selectPlayer(sdi::KitSlot player) {
        if (activeSlot() == player)
            return;
        m_fields->player = player;
        reloadPreviewFrames();
        refreshPaletteEditor();
    }

    CCPoint previewCenter(SimplePlayer *icon) {
        return m_mainLayer->convertToNodeSpace(icon->convertToWorldSpace(icon->getContentSize() / 2.f));
    }

    void addPaletteControls() {
        auto cube = nativePreview(0);
        auto ship = nativePreview(1);
        auto primary = m_modeButtons && m_modeButtons->count()
                           ? typeinfo_cast<CCNode *>(m_modeButtons->objectAtIndex(0))
                           : nullptr;
        if (!m_mainLayer || !cube || !ship || !primary)
            return;

        auto editor = CCNode::create();
        editor->setID("native-palette-editor"_spr);
        m_fields->editor = editor;
        m_mainLayer->addChild(editor, 15);

        auto first = previewCenter(cube);
        float step = previewCenter(ship).x - first.x;
        float cellWidth = std::clamp(step * .94f, 24.f, 49.f);
        m_fields->selectionSize = CCSize{cellWidth, 44.f};
        for (size_t i = 0; i < iconTypes.size(); ++i) {
            auto icon = nativePreview(i);
            if (!icon)
                continue;
            CCNode *hitbox = nullptr;
#ifdef GEODE_IS_DESKTOP
            if (i == 1)
                hitbox = VehicleMouseTarget::create([this] { switchVehicle(); });
#endif
            if (!hitbox)
                hitbox = CCNode::create();
            hitbox->setContentSize(m_fields->selectionSize);
            auto item = Button::createWithNode(hitbox, [this, i](auto) {
#ifdef GEODE_IS_MOBILE
                if (i == 1 && scopeMode() == previewMode(i)) {
                    switchVehicle();
                    return;
                }
#endif
                selectMode(static_cast<int>(previewMode(i)) + 1);
            });
            item->setPosition(previewCenter(icon));
            item->setTouchPriority(-515);
            item->setID(fmt::format("{}/palette-preview-{}", Mod::get()->getID(), i));
            editor->addChild(item);
            m_fields->previewButtons[i] = item;
        }
        auto outline = SelectionCorners::create(m_fields->selectionSize);
        editor->addChild(outline, 1);
        m_fields->selection = outline;

        auto edge =
            m_mainLayer->convertToNodeSpace(primary->convertToWorldSpace({0.f, primary->getContentHeight() / 2.f}));
        auto toolbar = CCNode::create();
        float start = first.x - cellWidth / 2.f + 18.f;
        toolbar->setPosition({start, edge.y});
        toolbar->setScale(std::clamp((edge.x - start - 8.f) / 123.f, .62f, 1.f));
        editor->addChild(toolbar);

        auto track = chip({65.f, 22.f}, {57, 57, 61});
        track->setPosition({32.5f, 0.f});
        toolbar->addChild(track);
        for (size_t i = 0; i < 2; ++i) {
            auto slot = i == 0 ? sdi::KitSlot::P1 : sdi::KitSlot::P2;
            auto button = textButton(
                toolbar, {17.f + static_cast<float>(i) * 31.f, 0.f}, {29.f, 18.f}, i == 0 ? "P1" : "P2",
                [this, slot](auto) { selectPlayer(slot); }, &m_fields->playerLabels[i]);
            button->setID(i == 0 ? "palette-player-1"_spr : "palette-player-2"_spr);
            m_fields->playerButtons[i] = button;
        }
        auto generalTrack = chip({54.f, 22.f}, {57, 57, 61});
        generalTrack->setPosition({96.f, 0.f});
        toolbar->addChild(generalTrack);
        m_fields->general = textButton(
            toolbar, {96.f, 0.f}, {50.f, 18.f}, "General", [this](auto) { selectMode(0); }, &m_fields->generalLabel);
    }

    void refreshPaletteEditor() {
        if (!m_fields->ready)
            return;
        bool enabled = sdi::kits::modeColorsEnabled();
        if (enabled && !m_fields->editor)
            addPaletteControls();
        if (!enabled)
            m_fields->scope = 0;
        if (m_fields->editor) {
            m_fields->editor->setVisible(enabled);
            for (size_t i = 0; i < m_fields->playerButtons.size(); ++i) {
                bool selected = i == static_cast<size_t>(activeSlot());
                styleSegment(m_fields->playerButtons[i], m_fields->playerLabels[i], selected);
            }
            auto scope = scopeMode();
            bool showSelection = false;
            for (size_t i = 0; scope && i < iconTypes.size(); ++i) {
                if (*scope == previewMode(i) && m_fields->previewButtons[i]) {
                    m_fields->selection->setMode(*scope);
                    m_fields->selection->setPosition(m_fields->previewButtons[i]->getPosition());
                    showSelection = true;
                    break;
                }
            }
            m_fields->selection->setActive(showSelection);
            styleSegment(m_fields->general, m_fields->generalLabel, !scope);
        }
        if (m_fields->m_pLabel)
            m_fields->m_pLabel->setVisible(!enabled);
        auto palette = sdi::kits::resolvePalette(activeSlot(), scopeMode());
        if (m_glowToggler)
            m_glowToggler->toggle(!palette.glow);
        toggleGlowItems(palette.glow);
        updateColorMode(m_colorMode);
        updateIconColors();
    }

    CCNode *colorCursor(int index) {
        if (!m_cursors || index < 0 || static_cast<unsigned>(index) >= m_cursors->count())
            return nullptr;
        return typeinfo_cast<CCNode *>(m_cursors->objectAtIndex(index));
    }

    void refreshLinks() {
        if (m_glowToggler)
            m_glowToggler->setEnabled(!linked(sdi::kits::Link::Glow));
        for (size_t i = 0; i < colorLinks.size(); ++i) {
            auto link = m_fields->linkButtons[i];
            if (!link)
                continue;
            auto mode = typeinfo_cast<CCNode *>(m_modeButtons->objectAtIndex(i));
            link->setVisible(mode && mode->isVisible() && linked(colorLinks[i]));
            if (mode) {
                auto position = mode->convertToWorldSpaceAR({12.f, 12.f});
                auto menu = link->getParent();
                link->setPosition(menu->convertToNodeSpace(position));
            }
        }
    }

    void unlinkColor(CCObject *sender) {
        sdi::kits::setLink(colorLinks[sender->getTag()], false);
    }

    bool init() {
        if (!CharacterColorPage::init())
            return false;

        m_fields->player = activeSlot();
        bool secondPlayer = activeSlot() == sdi::KitSlot::P2;
        if (secondPlayer) {
            reloadPreviewFrames();
            updateIconColors();
        }

        if (auto cursor = colorCursor(0)) {
            auto label = CCLabelBMFont::create(secondPlayer ? "P2" : "P1", "bigFont.fnt");
            m_fields->m_pLabel = label;
            label->setScale(0.3f);
            label->setAnchorPoint({secondPlayer ? 1.f : 0.f, 1.f});
            label->setColor(secondPlayer ? ccc3(0, 255, 255) : ccc3(255, 255, 0));
            label->setID("player-label"_spr);
            cursor->addChild(label);
            label->setPosition(
                {secondPlayer ? cursor->getContentWidth() - 2.5f : 2.5f, cursor->getContentHeight() - 1.f});
        }
        if (m_modeButtons && m_buttonMenu) {
            for (unsigned i = 0; i < colorLinks.size() && i < m_modeButtons->count(); ++i) {
                auto sprite = sdi::ui::linkSprite(13.f);
                if (!sprite)
                    continue;
                auto link =
                    CCMenuItemSpriteExtra::create(sprite, this, menu_selector(MyCharacterColorPage::unlinkColor));
                link->setID(fmt::format("{}/unlink-color-{}", Mod::get()->getID(), i));
                link->setTag(i);
                m_buttonMenu->addChild(link, 10);
                m_fields->linkButtons[i] = link;
            }
            refreshLinks();
        }
        m_fields->ready = true;
        if (secondPlayer || sdi::kits::modeColorsEnabled())
            refreshPaletteEditor();
        m_fields->linkListener = sdi::kits::AppearanceChanged{}.listen([this] {
            if (isRunning())
                refreshPaletteEditor();
        });
        return true;
    }

    void toggleShip(CCObject *sender) {
        CharacterColorPage::toggleShip(sender);
        if (sender)
            m_fields->vehicle = sender->getTag() == 8 ? IconType::Jetpack : IconType::Ship;
        if (m_fields->ready && (activeSlot() == sdi::KitSlot::P2 || sdi::kits::modeColorsEnabled())) {
            reloadPreviewFrames();
            if (scopeMode() == IconType::Ship || scopeMode() == IconType::Jetpack) {
                m_fields->scope = static_cast<int>(m_fields->vehicle) + 1;
            }
            refreshPaletteEditor();
        }
    }

    void updateColorMode(int p0) {
        CharacterColorPage::updateColorMode(p0);
        refreshLinks();

        if (auto cursor = colorCursor(p0); cursor && m_fields->m_pLabel) {
            m_fields->m_pLabel->removeFromParentAndCleanup(false);
            cursor->addChild(m_fields->m_pLabel.data());
        }

        if ((activeSlot() == sdi::KitSlot::P2 || editingMode()) && m_colorButtons) {
            auto palette = sdi::kits::resolvePalette(activeSlot(), scopeMode());
            const std::array indices{palette.primary, palette.secondary, palette.glowColor};
            for (auto [id, sprite] : CCDictionaryExt<intptr_t, ColorChannelSprite *>(m_colorButtons)) {
                for (size_t i = 0; i < indices.size(); ++i) {
                    if (id == indices[i] && sprite)
                        centerCursor(colorCursor(static_cast<int>(i)), sprite);
                }
            }
        }
    }

    void onPlayerColor(CCObject *sender) {
        if (!sender)
            return;
        if (activeSlot() == sdi::KitSlot::P2 && m_colorMode >= 0 && m_colorMode <= 2) {
            auto link = colorLinks[m_colorMode];
            if (sdi::kits::isLinked(link)) {
                sdi::ui::showLinkedHint();
                return;
            }
        }

        if (editingMode() && m_colorMode >= 0 && m_colorMode < 3) {
            int value = sender->getTag();
            auto type = m_colorMode == 0 ? UnlockType::Col1 : UnlockType::Col2;
            if (!GameManager::get()->isColorUnlocked(value, type)) {
                if (m_delegate)
                    m_delegate->showUnlockPopup(value, type);
                return;
            }
            constexpr std::array channels{&sdi::ModePalette::primary, &sdi::ModePalette::secondary,
                                          &sdi::ModePalette::glowColor};
            auto field = channels[m_colorMode];
            editMode([field, value](auto &palette) { palette.*field = value; });
            return;
        }

        UnlockType ut;
        auto GM = GameManager::get();

        switch (m_colorMode) {
        case 0:
            ut = UnlockType::Col1;
            break;
        default:
            ut = UnlockType::Col2;
            break;
        }

        if (m_colorMode >= 0 && m_colorMode <= 2 && activeSlot() == sdi::KitSlot::P2) {
            if (!GM->isColorUnlocked(sender->getTag(), ut)) {
                if (m_delegate)
                    m_delegate->showUnlockPopup(sender->getTag(), ut);
                return;
            }
            static constexpr auto fields = {sdi::kits::primary, sdi::kits::secondary, sdi::kits::glowColor};
            auto const &field = fields.begin()[m_colorMode];

            if (sdi::kits::read(sdi::KitSlot::P2, field) != sender->getTag()) {
                centerCursor(colorCursor(m_colorMode), typeinfo_cast<CCNode *>(sender));
                sdi::kits::write(sdi::KitSlot::P2, field, sender->getTag());
            } else if (m_delegate) {
                m_delegate->showUnlockPopup(sender->getTag(), ut);
            }

            updateIconColors();
        } else {
            CharacterColorPage::onPlayerColor(sender);
        }
        if (sdi::kits::modeColorsEnabled())
            sdi::kits::AppearanceChanged{}.send();
        else
            sdi::appearance::queueUpdate();
    }

    void toggleGlow(CCObject *sender) {
        if (editingMode()) {
            if (!linked(sdi::kits::Link::Glow)) {
                auto toggle = typeinfo_cast<CCMenuItemToggler *>(sender);
                if (toggle)
                    editMode([toggle](auto &palette) { palette.glow = toggle->isOn(); });
            }
            return;
        }
        if (activeSlot() == sdi::KitSlot::P2) {
            if (sdi::kits::isLinked(sdi::kits::Link::Glow))
                return;
            sdi::kits::write(sdi::KitSlot::P2, sdi::kits::glow, static_cast<CCMenuItemToggler *>(sender)->isOn());
            updateIconColors();
        } else {
            CharacterColorPage::toggleGlow(sender);
        }
        if (sdi::kits::modeColorsEnabled())
            sdi::kits::AppearanceChanged{}.send();
        else
            sdi::appearance::queueUpdate();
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
